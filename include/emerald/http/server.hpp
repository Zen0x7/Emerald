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
  server(boost::asio::any_io_executor executor, router const& routes,
         std::string_view address, unsigned short port);
  ~server();
  server(server&&) noexcept;
  server& operator=(server&&) noexcept;
  server(const server&) = delete;
  server& operator=(const server&) = delete;

  // Puerto real del acceptor (útil con port 0 en tests).
  unsigned short port() const noexcept;

  boost::asio::awaitable<void> run();

 private:
  struct impl;
  std::unique_ptr<impl> impl_;
};

}  // namespace emerald::http
