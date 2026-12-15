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
#include <boost/beast/core/tcp_stream.hpp>
#include <boost/beast/http.hpp>

#include <chrono>
#include <memory_resource>
#include <string>
#include <utility>
#include <vector>

#include <emerald/core/arena.hpp>

namespace beast = boost::beast;
namespace beast_http = beast::http;
namespace asio = boost::asio;
using tcp = asio::ip::tcp;

namespace emerald::http {

struct server::impl {
  router const* routes;
  tcp::acceptor acceptor;

  impl(asio::any_io_executor executor, router const& r,
       std::string_view address, unsigned short port)
      : routes(&r),
        acceptor(executor,
                 tcp::endpoint(asio::ip::make_address(std::string(address)),
                               port)) {
    acceptor.set_option(tcp::acceptor::reuse_address(true));
  }

  // One coroutine per connection on its own strand: no cache line bounces
  // between workers, no shared mutex on the request path.
  static asio::awaitable<void> handle(tcp::socket socket,
                                      router const& routes) {
    beast::tcp_stream stream(std::move(socket));
    beast::flat_buffer buffer;
    core::arena arena;
    beast::error_code ec;

    for (;;) {
      beast_http::request<beast_http::string_body> req;
      stream.expires_after(std::chrono::seconds(30));
      co_await beast_http::async_read(stream, buffer, req,
                                asio::redirect_error(asio::use_awaitable, ec));
      if (ec) co_return;

      std::pmr::vector<header_view> headers{arena.resource()};
      for (auto const& field : req) {
        headers.emplace_back(field.name_string(), field.value());
      }

      request view;
      detail::request_access::set(view, req.method_string(), req.target(),
                                  req.body(), headers);
      context ctx{view, &arena, nullptr};
      auto out = co_await routes.dispatch(ctx);

      beast_http::response<beast_http::string_body> res{
          static_cast<beast_http::status>(out.status()), req.version()};
      for (auto const& h : out.headers()) {
        res.set(std::string(h.first), std::string(h.second));
      }
      res.body() = std::move(out).take_body();
      res.prepare_payload();

      stream.expires_after(std::chrono::seconds(30));
      co_await beast_http::async_write(stream, res, asio::use_awaitable);
      if (!req.keep_alive()) break;
    }
  }
};

server::server(asio::any_io_executor executor, router const& r,
               std::string_view address, unsigned short port)
    : impl_(std::make_unique<impl>(executor, r, address, port)) {}
server::~server() = default;
server::server(server&&) noexcept = default;
server& server::operator=(server&&) noexcept = default;

unsigned short server::port() const noexcept {
  return impl_->acceptor.local_endpoint().port();
}

asio::awaitable<void> server::run() {
  // El acceptor ya fue creado en el constructor; el listener corre en el
  // executor de la corutina que invoca run().
  auto executor = co_await asio::this_coro::executor;
  for (;;) {
    tcp::socket socket = co_await impl_->acceptor.async_accept(asio::use_awaitable);
    asio::co_spawn(asio::make_strand(executor),
                   impl::handle(std::move(socket), *impl_->routes),
                   asio::detached);
  }
}

}  // namespace emerald::http
