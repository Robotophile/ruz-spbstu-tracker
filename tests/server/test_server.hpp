#pragma once

#include <server/database.hpp>
#include <server/routes.hpp>
#include <server/ruz_client.hpp>

#include <httplib.h>
#include <nlohmann/json.hpp>

#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <thread>

namespace server_test {

  // Answer of the server under test.
  struct Reply {
    int status = 0;
    std::string body;
    httplib::Headers headers;

    [[nodiscard]] nlohmann::json json() const { return nlohmann::json::parse(body); }

    // Value of the "error" field, or an empty string if the body has none.
    [[nodiscard]] std::string error() const {
      const auto parsed = nlohmann::json::parse(body, nullptr, false);
      if (!parsed.is_object() || !parsed.contains("error") || !parsed["error"].is_string())
        return {};
      return parsed["error"].get<std::string>();
    }

    [[nodiscard]] std::string header(const std::string& name) const {
      const auto found = headers.find(name);
      return found == headers.end() ? std::string{} : found->second;
    }
  };

  // The real routes of the project server running on a random local port.
  // RUZ is replaced by an address where nobody listens, so every request that needs
  // RUZ ends with 502; requests that fail validation never reach RUZ at all.
  class TestServer {
  public:
    // `database` may be null: the server then answers 503 to everything that needs it.
    explicit TestServer(const server::Database* database = nullptr) : ruz_("127.0.0.1") {
      http_.set_payload_max_length(16 * 1024); // the same limit as in server::run()
      server::register_all_routes(http_, ruz_, database);

      port_ = http_.bind_to_any_port("127.0.0.1");
      if (port_ < 0)
        throw std::runtime_error("failed to bind a port for the test server");
      thread_ = std::thread([this] { http_.listen_after_bind(); });

      // Never wait for the server forever: a test must fail, not hang.
      const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
      while (!http_.is_running()) {
        if (std::chrono::steady_clock::now() > deadline) {
          http_.stop();
          thread_.join();
          throw std::runtime_error("the test server did not start in time");
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
      }
    }

    TestServer(const TestServer&) = delete;
    TestServer& operator=(const TestServer&) = delete;

    ~TestServer() {
      http_.stop();
      thread_.join();
    }

    [[nodiscard]] std::uint16_t port() const noexcept {
      return static_cast<std::uint16_t>(port_);
    }

    [[nodiscard]] Reply get(
        const std::string& path, const httplib::Headers& headers = {}) const {
      return wrap(client().Get(path, headers));
    }

    [[nodiscard]] Reply post(const std::string& path, const std::string& body,
        const httplib::Headers& headers = {}) const {
      return wrap(client().Post(path, headers, body, "application/json"));
    }

    [[nodiscard]] Reply del(
        const std::string& path, const httplib::Headers& headers = {}) const {
      return wrap(client().Delete(path, headers));
    }

  private:
    [[nodiscard]] httplib::Client client() const {
      httplib::Client http_client("127.0.0.1", port_);
      http_client.set_connection_timeout(3, 0);
      http_client.set_read_timeout(10, 0);
      http_client.set_write_timeout(5, 0);
      return http_client;
    }

    [[nodiscard]] static Reply wrap(const httplib::Result& result) {
      if (!result)
        throw std::runtime_error("request failed: " + httplib::to_string(result.error()));
      return Reply{ result->status, result->body, result->headers };
    }

    // Declared in this order on purpose: the routes use ruz_, so http_ must be destroyed first.
    server::RuzClient ruz_;
    httplib::Server http_;
    std::thread thread_;
    int port_ = 0;
  };

}
