#pragma once

#include <client/network/api_client.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

namespace client_test {

  using TokenResult = client::ApiResult<common::AuthResponse>;

  inline TokenResult token_ok(std::string token, int status = 200) {
    return TokenResult::ok(common::AuthResponse{ std::move(token) }, status);
  }

  inline TokenResult token_error(std::string message, int status = 0) {
    return TokenResult::fail(std::move(message), status);
  }

  template <typename Predicate>
  [[nodiscard]] bool wait_until(Predicate predicate,
      std::chrono::milliseconds timeout = std::chrono::seconds(3)) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
      if (predicate()) {
        return true;
      }
      const auto wake_time = std::min(deadline,
          std::chrono::steady_clock::now() + std::chrono::milliseconds(2));
      std::this_thread::sleep_until(wake_time);
    }
    return predicate();
  }

  class FakeApiClient : public client::IApiClient {
  public:
    void set_auth_token(std::string token) override {
      std::lock_guard<std::mutex> lock(mutex_);
      auth_token_ = std::move(token);
    }

    [[nodiscard]] std::string get_auth_token() const override {
      std::lock_guard<std::mutex> lock(mutex_);
      return auth_token_;
    }

    TokenResult request_token(std::string_view username) override {
      TokenResult answer;
      std::chrono::milliseconds pause;
      {
        std::lock_guard<std::mutex> lock(mutex_);
        usernames_.emplace_back(username);
        answer = result_;
        pause = delay_;
      }
      if (pause.count() > 0)
        std::this_thread::sleep_for(pause);
      return answer;
    }

    client::ApiResult<common::FavoritesResponse> get_favorites() override {
      std::lock_guard<std::mutex> lock(mutex_);
      return favorites_result_;
    }

    client::ApiResult<common::FavoriteItem>
    add_favorite(std::string_view type, int64_t object_id) override {
      std::lock_guard<std::mutex> lock(mutex_);
      last_favorite_type_ = type;
      last_object_id_ = object_id;
      return favorite_result_;
    }

    client::ApiResult<bool> delete_favorite(int64_t id) override {
      std::lock_guard<std::mutex> lock(mutex_);
      last_favorite_id_ = id;
      return delete_favorite_result_;
    }

    client::ApiResult<common::ScheduleResponse>
    get_group_schedule(int64_t id, std::string_view date) override {
      std::lock_guard<std::mutex> lock(mutex_);
      last_schedule_type_ = "group";
      last_schedule_id_ = id;
      last_schedule_date_ = date;
      return schedule_result_;
    }

    client::ApiResult<common::ScheduleResponse>
    get_teacher_schedule(int64_t id, std::string_view date) override {
      std::lock_guard<std::mutex> lock(mutex_);
      last_schedule_type_ = "teacher";
      last_schedule_id_ = id;
      last_schedule_date_ = date;
      return schedule_result_;
    }

    client::ApiResult<std::vector<common::FacultyGroupEntry>> get_groups() override {
      std::lock_guard<std::mutex> lock(mutex_);
      return groups_result_;
    }

    client::ApiResult<common::TeachersResponse> get_teachers() override {
      std::lock_guard<std::mutex> lock(mutex_);
      return teachers_result_;
    }

    void set_favorites_result(client::ApiResult<common::FavoritesResponse> result) {
      std::lock_guard<std::mutex> lock(mutex_);
      favorites_result_ = std::move(result);
    }

    void set_favorite_result(client::ApiResult<common::FavoriteItem> result) {
      std::lock_guard<std::mutex> lock(mutex_);
      favorite_result_ = std::move(result);
    }

    void set_delete_favorite_result(client::ApiResult<bool> result) {
      std::lock_guard<std::mutex> lock(mutex_);
      delete_favorite_result_ = std::move(result);
    }

    void set_schedule_result(client::ApiResult<common::ScheduleResponse> result) {
      std::lock_guard<std::mutex> lock(mutex_);
      schedule_result_ = std::move(result);
    }

    void
    set_groups_result(client::ApiResult<std::vector<common::FacultyGroupEntry>> result) {
      std::lock_guard<std::mutex> lock(mutex_);
      groups_result_ = std::move(result);
    }

    void set_teachers_result(client::ApiResult<common::TeachersResponse> result) {
      std::lock_guard<std::mutex> lock(mutex_);
      teachers_result_ = std::move(result);
    }

    void set_result(TokenResult result) {
      std::lock_guard<std::mutex> lock(mutex_);
      result_ = std::move(result);
    }

    void set_delay(std::chrono::milliseconds delay) {
      std::lock_guard<std::mutex> lock(mutex_);
      delay_ = delay;
    }

    [[nodiscard]] std::vector<std::string> usernames() const {
      std::lock_guard<std::mutex> lock(mutex_);
      return usernames_;
    }

    [[nodiscard]] std::size_t calls() const { return usernames().size(); }

    [[nodiscard]] std::string last_favorite_type() const {
      std::lock_guard<std::mutex> lock(mutex_);
      return last_favorite_type_;
    }

    [[nodiscard]] int64_t last_object_id() const {
      std::lock_guard<std::mutex> lock(mutex_);
      return last_object_id_;
    }

    [[nodiscard]] int64_t last_favorite_id() const {
      std::lock_guard<std::mutex> lock(mutex_);
      return last_favorite_id_;
    }

    [[nodiscard]] std::string last_schedule_type() const {
      std::lock_guard<std::mutex> lock(mutex_);
      return last_schedule_type_;
    }

    [[nodiscard]] int64_t last_schedule_id() const {
      std::lock_guard<std::mutex> lock(mutex_);
      return last_schedule_id_;
    }

    [[nodiscard]] std::string last_schedule_date() const {
      std::lock_guard<std::mutex> lock(mutex_);
      return last_schedule_date_;
    }

  private:
    mutable std::mutex mutex_;
    std::string auth_token_;
    std::string last_favorite_type_;
    int64_t last_object_id_ = 0;
    int64_t last_favorite_id_ = 0;
    std::string last_schedule_type_;
    int64_t last_schedule_id_ = 0;
    std::string last_schedule_date_;
    TokenResult result_ = token_ok("fake-token");
    client::ApiResult<common::FavoritesResponse> favorites_result_ =
        client::ApiResult<common::FavoritesResponse>::ok({});
    client::ApiResult<common::FavoriteItem> favorite_result_ =
        client::ApiResult<common::FavoriteItem>::ok({});
    client::ApiResult<bool> delete_favorite_result_ = client::ApiResult<bool>::ok(true);
    client::ApiResult<common::ScheduleResponse> schedule_result_ =
        client::ApiResult<common::ScheduleResponse>::ok({});
    client::ApiResult<std::vector<common::FacultyGroupEntry>> groups_result_ =
        client::ApiResult<std::vector<common::FacultyGroupEntry>>::ok({});
    client::ApiResult<common::TeachersResponse> teachers_result_ =
        client::ApiResult<common::TeachersResponse>::ok({});
    std::chrono::milliseconds delay_{ 0 };
    std::vector<std::string> usernames_;
  };

}
