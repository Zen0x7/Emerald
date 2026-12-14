#include <emerald/http/server.hpp>

#include "request_access.hpp"

#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/this_coro.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>

#include <string>
#include <utility>
#include <vector>

namespace beast = boost::beast;
namespace beast_http = beast::http;
namespace asio = boost::asio;
using tcp = asio::ip::tcp;

namespace emerald::http {

struct server::impl {
  router const* routes;

  explicit impl(router const& r) noexcept : routes(&r) {}

  // One coroutine per connection on its own strand: no cache line bounces
  // between workers, no shared mutex on the request path.
  static asio::awaitable<void> handle(tcp::socket socket,
                                      router const& routes) {
    beast::flat_buffer buffer;
    beast::error_code ec;

    for (;;) {
      beast_http::request<beast_http::string_body> req;
      co_await beast_http::async_read(socket, buffer, req,
                                asio::redirect_error(asio::use_awaitable, ec));
      if (ec) co_return;

      std::vector<header_view> headers;
      for (auto const& field : req) {
        headers.emplace_back(field.name_string(), field.value());
      }

      request view;
      detail::request_access::set(view, req.method_string(), req.target(),
                                  req.body(), headers);
      auto out = co_await routes.dispatch(view);

      beast_http::response<beast_http::string_body> res{
          static_cast<beast_http::status>(out.status()), req.version()};
      for (auto const& h : out.headers()) {
        res.set(std::string(h.first), std::string(h.second));
      }
      res.body() = std::string(out.body());
      res.prepare_payload();

      co_await beast_http::async_write(socket, res, asio::use_awaitable);
      if (!req.keep_alive()) break;
    }
  }
};

server::server(asio::any_io_executor, router const& r)
    : impl_(std::make_unique<impl>(r)) {}
server::~server() = default;
server::server(server&&) noexcept = default;
server& server::operator=(server&&) noexcept = default;

asio::awaitable<void> server::run(std::string_view address,
                                  unsigned short port) {
  auto executor = co_await asio::this_coro::executor;
  tcp::endpoint endpoint(asio::ip::make_address(std::string(address)), port);
  tcp::acceptor acceptor(executor, endpoint);
  acceptor.set_option(tcp::acceptor::reuse_address(true));

  for (;;) {
    tcp::socket socket = co_await acceptor.async_accept(asio::use_awaitable);
    asio::co_spawn(asio::make_strand(executor),
                   impl::handle(std::move(socket), *impl_->routes),
                   asio::detached);
  }
}

}  // namespace emerald::http
