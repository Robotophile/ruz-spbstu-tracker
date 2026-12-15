#include <client/app/client_controller.hpp>
#include <client/storage/file_token_storage.hpp>

#include "fake_server.hpp"
#include "fake_token_storage.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <filesystem>
#include <memory>
#include <string>

using client::AuthStatus;
using client_test::token_error;
using client_test::token_ok;
using client_test::wait_until;

namespace {

  client::ClientConfig make_config() {
    client::ClientConfig config;
    config.host = "example.org";
    config.port = 9090;
    config.username = "kate";
    return config;
  }

  class ClientControllerTest : public testing::Test {
  protected:
    bool wait_for_status(AuthStatus status) {
      return wait_until([&] { return controller.get_state().status == status; });
    }

    std::shared_ptr<client_test::FakeApiClient> fake =
        std::make_shared<client_test::FakeApiClient>();
    std::shared_ptr<client_test::MemoryTokenStorage> storage =
        std::make_shared<client_test::MemoryTokenStorage>();
    std::shared_ptr<client::AsyncApiClient> async =
        std::make_shared<client::AsyncApiClient>(fake);
    client::ClientController controller{ make_config(), storage, async };
  };

}

TEST(ClientControllerInitialState, InitialStateDescribesConfig) {
  auto fake = std::make_shared<client_test::FakeApiClient>();
  auto storage = std::make_shared<client_test::MemoryTokenStorage>();
  client::ClientController controller{ make_config(), storage, nullptr };

  const auto state = controller.get_state();

  EXPECT_EQ(state.status, AuthStatus::CheckingLocal);
  EXPECT_EQ(state.server_url, "example.org:9090");
  EXPECT_EQ(state.username, "kate");
  EXPECT_TRUE(state.token.empty());
  EXPECT_EQ(state.storage_path, "In-memory / Custom");
}

#if 0

TEST_F(ClientControllerTest, ShowsPathOfFileStorage) {
  const auto path =
      std::filesystem::temp_directory_path() / "ruz-controller-test" / "token";
  auto file_storage = std::make_shared<client::FileTokenStorage>(path);
  client::ClientController file_controller(make_config(), file_storage, async);

  EXPECT_EQ(file_controller.get_state().storage_path, path.string());
}

TEST_F(ClientControllerTest, StartUsesSavedTokenWithoutAskingServer) {
  storage->set_token("saved-token");

  controller.start();

  const auto state = controller.get_state();
  EXPECT_EQ(state.status, AuthStatus::TokenLoaded);
  EXPECT_EQ(state.token, "saved-token");
  EXPECT_EQ(fake->calls(), 0u);
}

TEST_F(ClientControllerTest, StartRequestsAndStoresTokenWhenNoneSaved) {
  fake->set_result(token_ok("new-token"));

  controller.start();

  ASSERT_TRUE(wait_for_status(AuthStatus::TokenObtained));
  EXPECT_EQ(controller.get_state().token, "new-token");
  EXPECT_EQ(storage->load_token().value_or(""), "new-token");
  EXPECT_EQ(fake->usernames(), (std::vector<std::string>{ "kate" }));
}

TEST_F(ClientControllerTest, ServerErrorLeadsToErrorStatusAndKeepsNothing) {
  fake->set_result(token_error("User not allowed", 403));

  controller.start();

  ASSERT_TRUE(wait_for_status(AuthStatus::Error));
  const auto state = controller.get_state();
  EXPECT_NE(state.status_message.find("User not allowed"), std::string::npos);
  EXPECT_TRUE(state.token.empty());
  EXPECT_FALSE(storage->has_token());
}

TEST_F(ClientControllerTest, StorageWriteFailureLeadsToErrorStatus) {
  storage->set_fail_save(true);

  controller.start();

  ASSERT_TRUE(wait_for_status(AuthStatus::Error));
  EXPECT_FALSE(controller.get_state().status_message.empty());
  EXPECT_FALSE(storage->has_token());
}

TEST_F(ClientControllerTest, ClearTokenRemovesStoredTokenAndResetsState) {
  storage->set_token("saved-token");
  controller.start();
  ASSERT_EQ(controller.get_state().status, AuthStatus::TokenLoaded);

  controller.clear_token();

  const auto state = controller.get_state();
  EXPECT_EQ(state.status, AuthStatus::CheckingLocal);
  EXPECT_TRUE(state.token.empty());
  EXPECT_FALSE(storage->has_token());
  EXPECT_EQ(storage->clear_calls(), 1);
}

TEST_F(ClientControllerTest, CanRequestTokenAgain) {
  fake->set_result(token_ok("first"));
  controller.request_token_from_server();
  ASSERT_TRUE(wait_until([&] { return controller.get_state().token == "first"; }));

  fake->set_result(token_ok("second"));
  controller.request_token_from_server();

  ASSERT_TRUE(wait_until([&] { return controller.get_state().token == "second"; }));
  EXPECT_EQ(storage->load_token().value_or(""), "second");
  EXPECT_EQ(fake->calls(), 2u);
}

TEST_F(ClientControllerTest, NotifiesAboutEveryStateChange) {
  storage->set_token("saved-token");
  std::atomic<int> notifications{ 0 };
  controller.set_on_state_changed([&] { ++notifications; });

  controller.start();

  EXPECT_EQ(notifications.load(), 2);
}
#endif

TEST_F(ClientControllerTest, LoadsFavoritesAndSelectsFirstFavorite) {
  common::FavoritesResponse favorites{ { { 1, "group", { 12, "5140904/40105" } } } };
  fake->set_favorites_result(client::ApiResult<common::FavoritesResponse>::ok(favorites));

  controller.load_favorites();

  ASSERT_TRUE(wait_until([&] {
    const auto state = controller.get_state();
    return state.favorites.size() == 1 && state.active_target_id == 12;
  }));

  const auto state = controller.get_state();
  EXPECT_EQ(state.favorites[0].object.name, "5140904/40105");
  EXPECT_EQ(state.active_target_type, "group");
}

TEST_F(ClientControllerTest, LoadsGroupAndTeacherCatalogs) {
  std::vector<common::FacultyGroupEntry> groups{ { { 1, "Faculty", "F" },
      { { 12, "Group", 0, "", 0, "", 0 } } } };
  common::TeachersResponse teachers{ { { 21, 0, "Teacher", "", "" } } };
  fake->set_groups_result(
      client::ApiResult<std::vector<common::FacultyGroupEntry>>::ok(groups));
  fake->set_teachers_result(client::ApiResult<common::TeachersResponse>::ok(teachers));

  controller.load_catalog();

  ASSERT_TRUE(wait_until([&] {
    const auto state = controller.get_state();
    return state.faculties.size() == 1 && state.teachers.size() == 1;
  }));

  const auto state = controller.get_state();
  EXPECT_EQ(state.faculties[0].groups[0].name, "Group");
  EXPECT_EQ(state.teachers[0].full_name, "Teacher");
}

TEST_F(ClientControllerTest, SelectTargetUpdatesCurrentSchedule) {
  common::ScheduleResponse schedule;
  schedule.week.date_start = "2026-12-14";
  schedule.week.date_end = "2026-12-20";
  schedule.group = common::TargetRef{ 12, "Group" };
  fake->set_schedule_result(client::ApiResult<common::ScheduleResponse>::ok(schedule));

  controller.select_target("group", 12, "Group");

  ASSERT_TRUE(
      wait_until([&] { return controller.get_state().current_schedule.has_value(); }));

  const auto state = controller.get_state();
  EXPECT_EQ(state.active_target_id, 12);
  EXPECT_EQ(state.active_target_name, "Group");
  EXPECT_EQ(state.status_message, "Schedule loaded");
}

TEST_F(ClientControllerTest, ImportantLessonCanBeToggled) {
  common::LessonItem lesson;
  lesson.subject = "Mathematics";

  EXPECT_FALSE(controller.is_lesson_important(lesson));
  EXPECT_TRUE(controller.toggle_important_lesson(lesson));
  EXPECT_TRUE(controller.is_lesson_important(lesson));
  EXPECT_FALSE(controller.toggle_important_lesson(lesson));
  EXPECT_FALSE(controller.is_lesson_important(lesson));
}
