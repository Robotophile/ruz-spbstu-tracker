#include "app/client_controller.hpp"

#include "client_test_doubles.hpp"
#include "storage/file_token_storage.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <filesystem>
#include <memory>
#include <string>

using client::ApiResult;
using client::AuthStatus;
using client_test::FakeApiClient;
using client_test::MemoryTokenStorage;
using client_test::wait_until;

namespace {

  client::ClientConfig make_config() {
    client::ClientConfig config;
    config.host = "example.org";
    config.port = 9090;
    config.username = "kate";
    return config;
  }

  // Всё, что нужно контроллеру. Порядок полей важен: контроллер удаляется первым,
  // а фоновый поток AsyncApiClient останавливается последним.
  struct Fixture {
    std::shared_ptr<FakeApiClient> fake = std::make_shared<FakeApiClient>();
    std::shared_ptr<MemoryTokenStorage> storage = std::make_shared<MemoryTokenStorage>();
    std::shared_ptr<client::AsyncApiClient> async =
      std::make_shared<client::AsyncApiClient>(fake);
    client::ClientController controller{ make_config(), storage, async };

    bool wait_for_status(AuthStatus status) {
      return wait_until([&] { return controller.get_state().status == status; });
    }
  };

}

TEST(ClientController, InitialStateDescribesConfig) {
  Fixture f;
  const auto state = f.controller.get_state();

  EXPECT_EQ(state.status, AuthStatus::CheckingLocal);
  EXPECT_EQ(state.server_url, "example.org:9090");
  EXPECT_EQ(state.username, "kate");
  EXPECT_TRUE(state.token.empty());
  EXPECT_EQ(state.storage_path, "In-memory / Custom");
}

TEST(ClientController, ShowsPathOfFileStorage) {
  const auto path = std::filesystem::temp_directory_path() / "ruz-controller-test" / "token";
  auto fake = std::make_shared<FakeApiClient>();
  auto storage = std::make_shared<client::FileTokenStorage>(path);
  auto async = std::make_shared<client::AsyncApiClient>(fake);
  client::ClientController controller(make_config(), storage, async);

  EXPECT_EQ(controller.get_state().storage_path, path.string());
}

TEST(ClientController, StartUsesSavedTokenWithoutAskingServer) {
  Fixture f;
  f.storage->set_token("saved-token");

  f.controller.start();

  const auto state = f.controller.get_state();
  EXPECT_EQ(state.status, AuthStatus::TokenLoaded);
  EXPECT_EQ(state.token, "saved-token");
  EXPECT_EQ(f.fake->calls(), 0u);
}

TEST(ClientController, StartRequestsAndStoresTokenWhenNoneSaved) {
  Fixture f;
  f.fake->set_result(ApiResult<common::AuthResponse>::ok(common::AuthResponse{ "new-token" }));

  f.controller.start();

  ASSERT_TRUE(f.wait_for_status(AuthStatus::TokenObtained));
  const auto state = f.controller.get_state();
  EXPECT_EQ(state.token, "new-token");
  EXPECT_EQ(f.storage->load_token().value_or(""), "new-token");
  EXPECT_EQ(f.fake->usernames(), (std::vector<std::string>{ "kate" }));
}

TEST(ClientController, ServerErrorLeadsToErrorStatusAndKeepsNothing) {
  Fixture f;
  f.fake->set_result(ApiResult<common::AuthResponse>::fail("User not allowed", 403));

  f.controller.start();

  ASSERT_TRUE(f.wait_for_status(AuthStatus::Error));
  const auto state = f.controller.get_state();
  EXPECT_NE(state.status_message.find("User not allowed"), std::string::npos);
  EXPECT_TRUE(state.token.empty());
  EXPECT_FALSE(f.storage->has_token());
}

TEST(ClientController, StorageWriteFailureLeadsToErrorStatus) {
  Fixture f;
  f.storage->set_fail_save(true);

  f.controller.start();

  ASSERT_TRUE(f.wait_for_status(AuthStatus::Error));
  EXPECT_NE(f.controller.get_state().status_message.find("не удалось записать"),
            std::string::npos);
  EXPECT_FALSE(f.storage->has_token());
}

TEST(ClientController, ClearTokenRemovesStoredTokenAndResetsState) {
  Fixture f;
  f.storage->set_token("saved-token");
  f.controller.start();
  ASSERT_EQ(f.controller.get_state().status, AuthStatus::TokenLoaded);

  f.controller.clear_token();

  const auto state = f.controller.get_state();
  EXPECT_EQ(state.status, AuthStatus::CheckingLocal);
  EXPECT_TRUE(state.token.empty());
  EXPECT_FALSE(f.storage->has_token());
  EXPECT_EQ(f.storage->clear_calls(), 1);
}

TEST(ClientController, CanRequestTokenAgain) {
  Fixture f;
  f.fake->set_result(ApiResult<common::AuthResponse>::ok(common::AuthResponse{ "first" }));
  f.controller.request_token_from_server();
  ASSERT_TRUE(wait_until([&] { return f.controller.get_state().token == "first"; }));

  f.fake->set_result(ApiResult<common::AuthResponse>::ok(common::AuthResponse{ "second" }));
  f.controller.request_token_from_server();

  ASSERT_TRUE(wait_until([&] { return f.controller.get_state().token == "second"; }));
  EXPECT_EQ(f.storage->load_token().value_or(""), "second");
  EXPECT_EQ(f.fake->calls(), 2u);
}

TEST(ClientController, NotifiesAboutEveryStateChange) {
  Fixture f;
  f.storage->set_token("saved-token");
  std::atomic<int> notifications{ 0 };
  f.controller.set_on_state_changed([&] { ++notifications; });

  f.controller.start();

  // CheckingLocal, затем TokenLoaded
  EXPECT_EQ(notifications.load(), 2);
}
