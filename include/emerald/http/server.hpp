#pragma once

#include <boost/asio/any_io_executor.hpp>
#include <boost/asio/awaitable.hpp>
#include <memory>
#include <string_view>

#include <emerald/http/router.hpp>

namespace emerald::http {

// Pimpl: Beast headers are never exposed to consumers.
class server {
 public:
  explicit server(boost::asio::any_io_executor executor, router const& routes);
  ~server();
  server(server&&) noexcept;
  server& operator=(server&&) noexcept;
  server(const server&) = delete;
  server& operator=(const server&) = delete;

  boost::asio::awaitable<void> run(std::string_view address,
                                   unsigned short port);

 private:
  struct impl;
  std::unique_ptr<impl> impl_;
};

}  // namespace emerald::http
