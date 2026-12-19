#pragma once

#include <server/database.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <optional>
#include <random>
#include <sstream>
#include <string>

namespace server_test {

  // Address of a PostgreSQL database that the tests may use, for example
  // postgresql://postgres:secret@localhost:5432/mydb. Without it, tests that need a
  // database are skipped. The tables are created by server::Database itself and test data
  // is never removed, so use a database that is not important.
  [[nodiscard]] inline std::optional<std::string> database_url() {
    const char* url = std::getenv("RUZ_TEST_DATABASE_URL");
    if (url == nullptr || *url == '\0')
      return std::nullopt;
    return std::string(url);
  }

  // 64 random lowercase hex characters: the same shape as a token issued by the server.
  [[nodiscard]] inline std::string random_token() {
    std::random_device device;
    std::mt19937_64 generator(device());
    std::ostringstream token;
    token << std::hex << std::setfill('0');
    for (int part = 0; part < 4; ++part)
      token << std::setw(16) << generator();
    return token.str();
  }

  // A name that has not been used before, even by earlier runs against the same database.
  [[nodiscard]] inline std::string unique_name(const std::string& prefix) {
    return prefix + "-" + random_token().substr(0, 16);
  }

  class DatabaseFixture : public testing::Test {
  protected:
    void SetUp() override {
      const auto url = database_url();
      if (!url)
        GTEST_SKIP() << "Set RUZ_TEST_DATABASE_URL to run the PostgreSQL tests";
      database.emplace(*url);
    }

    std::optional<server::Database> database;
  };

}
