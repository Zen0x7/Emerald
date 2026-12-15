#include <emerald/mysql/pool.hpp>

#include <boost/asio/detached.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/mysql/any_address.hpp>
#include <boost/mysql/connection_pool.hpp>
#include <boost/mysql/pool_params.hpp>
#include <boost/mysql/results.hpp>

#include <memory>
#include <utility>

namespace emerald::mysql {

struct connection::impl {
  boost::mysql::pooled_connection conn;
};

connection::connection() : impl_(std::make_unique<impl>()) {}
connection::~connection() = default;
connection::connection(connection&&) noexcept = default;
connection& connection::operator=(connection&&) noexcept = default;
connection::operator bool() const noexcept {
  return impl_ != nullptr && impl_->conn.valid();
}

boost::asio::awaitable<void> connection::execute(std::string_view sql) {
  boost::mysql::results result;
  co_await impl_->conn.get().async_execute(
      std::string(sql), result, boost::asio::use_awaitable);
}

struct pool::impl {
  boost::mysql::connection_pool pool;

  impl(boost::asio::any_io_executor executor, config const& cfg)
      : pool(executor, make_params(cfg)) {
    pool.async_run(boost::asio::detached);
  }

  static boost::mysql::pool_params make_params(config const& cfg) {
    boost::mysql::pool_params params;
    params.server_address =
        boost::mysql::any_address(boost::mysql::host_and_port{
            .host = cfg.host, .port = cfg.port});
    params.username = cfg.user;
    params.password = cfg.password;
    params.database = cfg.database;
    params.ssl = boost::mysql::ssl_mode::enable;
    return params;
  }
};

pool::pool(boost::asio::any_io_executor executor, config cfg)
    : impl_(std::make_unique<impl>(executor, std::move(cfg))) {}
pool::~pool() = default;
pool::pool(pool&&) noexcept = default;
pool& pool::operator=(pool&&) noexcept = default;

boost::asio::awaitable<connection> pool::acquire() {
  auto leased = co_await impl_->pool.async_get_connection(
      boost::asio::use_awaitable);
  connection out;
  out.impl_->conn = std::move(leased);
  co_return out;
}

}  // namespace emerald::mysql
