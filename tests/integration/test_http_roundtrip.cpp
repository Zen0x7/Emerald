#include <emerald/http/request.hpp>
#include <emerald/http/response.hpp>
#include <emerald/http/router.hpp>
#include <emerald/http/server.hpp>

#include <boost/asio/awaitable.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>

#include <gtest/gtest.h>

#include <string>
#include <utility>

namespace asio = boost::asio;
namespace beast = boost::beast;
namespace beast_http = boost::beast::http;
using tcp = asio::ip::tcp;

TEST(Integration, RealHttpRoundTrip) {
  asio::io_context io;
  emerald::http::router routes;
  routes.get("/hello/{name}",
             [](emerald::http::request const &req) -> asio::awaitable<emerald::http::response> {
               co_return emerald::http::response::text(std::string(req.param("name")));
             });

  emerald::http::server server(io.get_executor(), routes, "127.0.0.1", 0);
  auto const port = server.port();
  ASSERT_GT(port, 0);

  asio::co_spawn(io, server.run(), asio::detached);

  std::pair<int, std::string> result;
  auto client = [&]() -> asio::awaitable<std::pair<int, std::string>> {
    tcp::socket socket(io);
    co_await socket.async_connect(tcp::endpoint(asio::ip::make_address("127.0.0.1"), port),
                                  asio::use_awaitable);

    beast_http::request<beast_http::string_body> req{beast_http::verb::get, "/hello/world", 11};
    req.set(beast_http::field::host, "localhost");
    co_await beast_http::async_write(socket, req, asio::use_awaitable);

    beast::flat_buffer buffer;
    beast_http::response<beast_http::string_body> res;
    co_await beast_http::async_read(socket, buffer, res, asio::use_awaitable);
    co_return std::pair<int, std::string>(static_cast<int>(res.result()), std::string(res.body()));
  };

  asio::co_spawn(io, client(), [&](std::exception_ptr e, std::pair<int, std::string> value) {
    if (e == nullptr)
      result = std::move(value);
    io.stop();
  });
  io.run();

  EXPECT_EQ(result.first, 200);
  EXPECT_EQ(result.second, "world");
}
