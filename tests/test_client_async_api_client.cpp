#include <client/network/async_api_client.hpp>

#include "fake_server.hpp
#include "fake_token_storage.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>

#include <memory>
#include <mutex>
#include <string>
#include <vector>

using client_test::token_error;
using client_test::token_ok;
using client_test::TokenResult;
using client_test::wait_until;

namespace {

  // Collects the results that arrive from the background thread.
  class Collector {
  public:
    [[nodiscard]] client::AsyncApiClient::TokenCallback callback() {
      return [this](const TokenResult& result) {
        std::lock_guard<std::mutex> lock(mutex_);
        results_.push_back(result);
      };
    }

    [[nodiscard]] std::vector<TokenResult> results() const {
      std::lock_guard<std::mutex> lock(mutex_);
      return results_;
    }

    [[nodiscard]] std::size_t size() const { return results().size(); }

  private:
    mutable std::mutex mutex_;
    std::vector<TokenResult> results_;
  };

  // Members are destroyed in reverse order: the async client (and its worker thread)
  // is stopped first, so no callback can outlive the collector or the fake.
  class AsyncApiClientTest : public testing::Test {
  protected:
    std::shared_ptr<client_test::FakeApiClient> fake =
        std::make_shared<client_test::FakeApiClient>();
    Collector collector;
    client::AsyncApiClient async{ fake };
  };

}

TEST_F(AsyncApiClientTest, DeliversSuccessfulResultToCallback) {
  fake->set_result(token_ok("token-42", 201));

  async.request_token_async("kate", collector.callback());
  ASSERT_TRUE(wait_until([&] { return collector.size() == 1; }));

  const auto result = collector.results().at(0);
  EXPECT_TRUE(result.is_ok());
  EXPECT_EQ(result.data.token, "token-42");
  EXPECT_EQ(result.status_code, 201);
  EXPECT_EQ(fake->usernames(), (std::vector<std::string>{ "kate" }));
}

TEST_F(AsyncApiClientTest, DeliversFailureToCallback) {
  fake->set_result(token_error("Invalid username", 400));

  async.request_token_async("", collector.callback());
  ASSERT_TRUE(wait_until([&] { return collector.size() == 1; }));

  const auto result = collector.results().at(0);
  EXPECT_FALSE(result.is_ok());
  EXPECT_EQ(result.error, "Invalid username");
  EXPECT_EQ(result.status_code, 400);
}

TEST_F(AsyncApiClientTest, ProcessesRequestsInOrder) {
  async.request_token_async("a", collector.callback());
  async.request_token_async("b", collector.callback());
  async.request_token_async("c", collector.callback());
  ASSERT_TRUE(wait_until([&] { return collector.size() == 3; }));

  EXPECT_EQ(fake->usernames(), (std::vector<std::string>{ "a", "b", "c" }));
}

TEST_F(AsyncApiClientTest, DoesNotBlockTheCaller) {
  fake->set_delay(std::chrono::milliseconds(300));

  const auto start = std::chrono::steady_clock::now();
  async.request_token_async("kate", collector.callback());
  const auto elapsed = std::chrono::steady_clock::now() - start;

  EXPECT_LT(elapsed, std::chrono::milliseconds(150)); // the request itself takes 300 ms
  EXPECT_TRUE(wait_until([&] { return collector.size() == 1; }));
}

TEST_F(AsyncApiClientTest, AcceptsEmptyCallback) {
  async.request_token_async("kate", nullptr);
  EXPECT_TRUE(wait_until([&] { return fake->calls() == 1; }));
}

TEST_F(AsyncApiClientTest, DestructorStopsIdleWorker) {
  {
    client::AsyncApiClient another(fake);
  } // must not hang
  SUCCEED();
}

TEST_F(AsyncApiClientTest, DeliversFavoritesResult) {
  std::atomic<bool> called{ false };

  async.get_favorites_async([&](const auto& result) {
    EXPECT_TRUE(result.is_ok());
    called = true;
  });

  EXPECT_TRUE(wait_until([&] { return called.load(); }));
}

TEST_F(AsyncApiClientTest, DeliversAddedFavoriteResult) {
  std::atomic<bool> called{ false };

  async.add_favorite_async("group", 12, [&](const auto& result) {
    EXPECT_TRUE(result.is_ok());
    called = true;
  });

  ASSERT_TRUE(wait_until([&] { return called.load(); }));
  EXPECT_EQ(fake->last_favorite_type(), "group");
  EXPECT_EQ(fake->last_object_id(), 12);
}

TEST_F(AsyncApiClientTest, DeliversDeletedFavoriteResult) {
  std::atomic<bool> called{ false };

  async.delete_favorite_async(5, [&](const auto& result) {
    EXPECT_TRUE(result.is_ok());
    EXPECT_TRUE(result.data);
    called = true;
  });

  ASSERT_TRUE(wait_until([&] { return called.load(); }));
  EXPECT_EQ(fake->last_favorite_id(), 5);
}

TEST_F(AsyncApiClientTest, DeliversGroupScheduleResult) {
  std::atomic<bool> called{ false };

  async.get_group_schedule_async(12, "2026-12-14", [&](const auto& result) {
    EXPECT_TRUE(result.is_ok());
    called = true;
  });

  ASSERT_TRUE(wait_until([&] { return called.load(); }));
  EXPECT_EQ(fake->last_schedule_type(), "group");
  EXPECT_EQ(fake->last_schedule_id(), 12);
  EXPECT_EQ(fake->last_schedule_date(), "2026-12-14");
}

TEST_F(AsyncApiClientTest, DeliversTeacherScheduleResult) {
  std::atomic<bool> called{ false };

  async.get_teacher_schedule_async(21, "2026-12-14", [&](const auto& result) {
    EXPECT_TRUE(result.is_ok());
    called = true;
  });

  ASSERT_TRUE(wait_until([&] { return called.load(); }));
  EXPECT_EQ(fake->last_schedule_type(), "teacher");
  EXPECT_EQ(fake->last_schedule_id(), 21);
  EXPECT_EQ(fake->last_schedule_date(), "2026-12-14");
}

TEST_F(AsyncApiClientTest, DeliversGroupsAndTeachersCatalogResults) {
  std::atomic<int> callbacks{ 0 };

  async.get_groups_async([&](const auto& result) {
    EXPECT_TRUE(result.is_ok());
    ++callbacks;
  });
  async.get_teachers_async([&](const auto& result) {
    EXPECT_TRUE(result.is_ok());
    ++callbacks;
  });

  EXPECT_TRUE(wait_until([&] { return callbacks.load() == 2; }));
}
