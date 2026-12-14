#include <emerald/core/inplace_function.hpp>
#include <emerald/http/request.hpp>
#include <emerald/http/response.hpp>
#include <emerald/http/router.hpp>

#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/io_context.hpp>
#include <gtest/gtest.h>

#include <string_view>
#include <utility>

namespace {

namespace asio = boost::asio;

emerald::http::response run(emerald::http::router const &router,
                            emerald::http::request const &req) {
  emerald::http::response out(500);
  asio::io_context io;
  asio::co_spawn(
      io, [&]() -> asio::awaitable<void> { out = co_await router.dispatch(req); }, asio::detached);
  io.run();
  return out;
}

} // namespace

TEST(Router, StaticRoute) {
  emerald::http::router router;
  router.get("/ping",
             [](emerald::http::request const &) -> asio::awaitable<emerald::http::response> {
               co_return emerald::http::response::text("pong");
             });

  auto out = run(router, emerald::http::request("GET", "/ping"));
  EXPECT_EQ(out.status(), 200);
  EXPECT_EQ(out.body(), "pong");
}

TEST(Router, ParameterBindingIsAView) {
  emerald::http::router router;
  std::string_view captured;
  router.get("/users/{id}",
             [&](emerald::http::request const &req) -> asio::awaitable<emerald::http::response> {
               captured = req.param("id");
               co_return emerald::http::response(204);
             });

  auto out = run(router, emerald::http::request("GET", "/users/42"));
  EXPECT_EQ(out.status(), 204);
  EXPECT_EQ(captured, "42");
}

TEST(Router, UnknownRouteIs404) {
  emerald::http::router router;
  auto out = run(router, emerald::http::request("GET", "/missing"));
  EXPECT_EQ(out.status(), 404);
}

TEST(InplaceFunction, MoveAndInvokeWithoutHeap) {
  int captured = 7;
  emerald::core::inplace_function<int(int)> fn([captured](int x) { return x + captured; });
  auto moved = std::move(fn);
  EXPECT_FALSE(static_cast<bool>(fn));
  EXPECT_EQ(moved(3), 10);
}
