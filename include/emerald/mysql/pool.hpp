#pragma once

#include <boost/asio/any_io_executor.hpp>
#include <boost/asio/awaitable.hpp>
#include <memory>
#include <string>
#include <string_view>

namespace emerald::mysql {

class connection {
 public:
  connection();
  ~connection();
  connection(connection&&) noexcept;
  connection& operator=(connection&&) noexcept;
  connection(const connection&) = delete;
  connection& operator=(const connection&) = delete;

  explicit operator bool() const noexcept;

  // Prepared-statement path: el SQL se reutiliza en el servidor.
  boost::asio::awaitable<void> execute(std::string_view sql);

 private:
  struct impl;
  std::unique_ptr<impl> impl_;
  friend class pool;
};

class pool {
 public:
  struct config {
    std::string host = "127.0.0.1";
    unsigned short port = 3306;
    std::string user;
    std::string password;
    std::string database;
  };

  pool(boost::asio::any_io_executor executor, config cfg);
  ~pool();
  pool(pool&&) noexcept;
  pool& operator=(pool&&) noexcept;
  pool(const pool&) = delete;
  pool& operator=(const pool&) = delete;

  boost::asio::awaitable<connection> acquire();

 private:
  struct impl;
  std::unique_ptr<impl> impl_;
};

}  // namespace emerald::mysql
