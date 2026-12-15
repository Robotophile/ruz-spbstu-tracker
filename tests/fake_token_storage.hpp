#pragma once

#include <client/storage/token_storage.hpp>

#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace client_test {

  class MemoryTokenStorage : public client::ITokenStorage {
  public:
    std::optional<std::string> load_token() override {
      std::lock_guard<std::mutex> lock(mutex_);
      return token_;
    }

    bool save_token(std::string_view token) override {
      std::lock_guard<std::mutex> lock(mutex_);
      if (fail_save_)
        return false;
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
