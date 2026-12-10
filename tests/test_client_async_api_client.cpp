#include "network/async_api_client.hpp"

#include "client_test_doubles.hpp"

#include <gtest/gtest.h>

#include <memory>
#include <mutex>
#include <string>
#include <vector>

using client::ApiResult;
using client_test::FakeApiClient;
using client_test::wait_until;

namespace {

  // Собирает результаты, которые приходят из фонового потока.
  class Collector {
  public:
    client::AsyncApiClient::TokenCallback callback() {
      return [this](const ApiResult<common::AuthResponse>& result) {
        std::lock_guard<std::mutex> lock(mutex_);
        results_.push_back(result);
      };
    }

    std::vector<ApiResult<common::AuthResponse>> results() const {
      std::lock_guard<std::mutex> lock(mutex_);
      return results_;
    }

    std::size_t size() const { return results().size(); }

  private:
    mutable std::mutex mutex_;
    std::vector<ApiResult<common::AuthResponse>> results_;
  };

}

TEST(AsyncApiClient, DeliversSuccessfulResultToCallback) {
  auto fake = std::make_shared<FakeApiClient>();
  fake->set_result(ApiResult<common::AuthResponse>::ok(common::AuthResponse{ "token-42" }, 201));
  Collector collector;

  {
    client::AsyncApiClient async(fake);
    async.request_token_async("kate", collector.callback());
    ASSERT_TRUE(wait_until([&] { return collector.size() == 1; }));
  }

  const auto result = collector.results().at(0);
  EXPECT_TRUE(result.is_ok());
  EXPECT_EQ(result.data.token, "token-42");
  EXPECT_EQ(result.status_code, 201);
  EXPECT_EQ(fake->usernames(), (std::vector<std::string>{ "kate" }));
}

TEST(AsyncApiClient, DeliversFailureToCallback) {
  auto fake = std::make_shared<FakeApiClient>();
  fake->set_result(ApiResult<common::AuthResponse>::fail("Invalid username", 400));
  Collector collector;

  {
    client::AsyncApiClient async(fake);
    async.request_token_async("", collector.callback());
    ASSERT_TRUE(wait_until([&] { return collector.size() == 1; }));
  }

  const auto result = collector.results().at(0);
  EXPECT_FALSE(result.is_ok());
  EXPECT_EQ(result.error, "Invalid username");
  EXPECT_EQ(result.status_code, 400);
}

TEST(AsyncApiClient, ProcessesRequestsInOrder) {
  auto fake = std::make_shared<FakeApiClient>();
  Collector collector;

  {
    client::AsyncApiClient async(fake);
    async.request_token_async("a", collector.callback());
    async.request_token_async("b", collector.callback());
    async.request_token_async("c", collector.callback());
    ASSERT_TRUE(wait_until([&] { return collector.size() == 3; }));
  }

  EXPECT_EQ(fake->usernames(), (std::vector<std::string>{ "a", "b", "c" }));
}

TEST(AsyncApiClient, DoesNotBlockTheCaller) {
  auto fake = std::make_shared<FakeApiClient>();
  fake->set_delay(std::chrono::milliseconds(300));
  Collector collector;

  client::AsyncApiClient async(fake);
  const auto start = std::chrono::steady_clock::now();
  async.request_token_async("kate", collector.callback());
  const auto elapsed = std::chrono::steady_clock::now() - start;

  EXPECT_LT(elapsed, std::chrono::milliseconds(150));  // сам запрос идёт 300 мс
  EXPECT_TRUE(wait_until([&] { return collector.size() == 1; }));
}

TEST(AsyncApiClient, AcceptsEmptyCallback) {
  auto fake = std::make_shared<FakeApiClient>();
  client::AsyncApiClient async(fake);
  async.request_token_async("kate", nullptr);
  EXPECT_TRUE(wait_until([&] { return fake->calls() == 1; }));
}

TEST(AsyncApiClient, DestructorStopsIdleWorker) {
  auto fake = std::make_shared<FakeApiClient>();
  { client::AsyncApiClient async(fake); }  // не должно зависнуть
  SUCCEED();
}
