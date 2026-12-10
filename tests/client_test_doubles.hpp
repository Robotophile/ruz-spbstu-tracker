#pragma once

// Заглушки для тестов клиента: «сервер» без сети и хранилище токена в памяти.

#include "network/api_client.hpp"
#include "storage/token_storage.hpp"

#include <chrono>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace client_test {

  // Ждёт, пока условие не выполнится (до timeout). Нужен для проверки фоновых потоков.
  template <typename Predicate>
  bool wait_until(Predicate predicate, std::chrono::milliseconds timeout = std::chrono::seconds(3)) {
    const auto deadline = std::chrono::steady_clock::now() + timeout;
    while (std::chrono::steady_clock::now() < deadline) {
      if (predicate()) return true;
      std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    return predicate();
  }

  // IApiClient, который возвращает заранее заданный результат и запоминает вызовы.
  class FakeApiClient : public client::IApiClient {
  public:
    client::ApiResult<common::AuthResponse> request_token(std::string_view username) override {
      client::ApiResult<common::AuthResponse> answer;
      std::chrono::milliseconds pause;
      {
        std::lock_guard<std::mutex> lock(mutex_);
        usernames_.emplace_back(username);
        answer = result_;
        pause = delay_;
      }
      if (pause.count() > 0) std::this_thread::sleep_for(pause);
      return answer;
    }

    void set_result(client::ApiResult<common::AuthResponse> result) {
      std::lock_guard<std::mutex> lock(mutex_);
      result_ = std::move(result);
    }

    void set_delay(std::chrono::milliseconds delay) {
      std::lock_guard<std::mutex> lock(mutex_);
      delay_ = delay;
    }

    std::vector<std::string> usernames() const {
      std::lock_guard<std::mutex> lock(mutex_);
      return usernames_;
    }

    std::size_t calls() const { return usernames().size(); }

  private:
    mutable std::mutex mutex_;
    client::ApiResult<common::AuthResponse> result_ =
      client::ApiResult<common::AuthResponse>::ok(common::AuthResponse{ "fake-token" });
    std::chrono::milliseconds delay_{ 0 };
    std::vector<std::string> usernames_;
  };

  // ITokenStorage в памяти. fail_save имитирует ошибку записи на диск.
  class MemoryTokenStorage : public client::ITokenStorage {
  public:
    std::optional<std::string> load_token() override {
      std::lock_guard<std::mutex> lock(mutex_);
      return token_;
    }

    bool save_token(std::string_view token) override {
      std::lock_guard<std::mutex> lock(mutex_);
      if (fail_save_) return false;
      token_ = std::string(token);
      return true;
    }

    bool clear_token() override {
      std::lock_guard<std::mutex> lock(mutex_);
      ++clear_calls_;
      const bool had_token = token_.has_value();
      token_.reset();
      return had_token;
    }

    bool has_token() const override {
      std::lock_guard<std::mutex> lock(mutex_);
      return token_.has_value();
    }

    void set_token(std::string token) {
      std::lock_guard<std::mutex> lock(mutex_);
      token_ = std::move(token);
    }

    void set_fail_save(bool fail) {
      std::lock_guard<std::mutex> lock(mutex_);
      fail_save_ = fail;
    }

    int clear_calls() const {
      std::lock_guard<std::mutex> lock(mutex_);
      return clear_calls_;
    }

  private:
    mutable std::mutex mutex_;
    std::optional<std::string> token_;
    bool fail_save_ = false;
    int clear_calls_ = 0;
  };

}
