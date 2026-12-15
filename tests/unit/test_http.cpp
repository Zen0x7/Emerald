#include <emerald/http/middleware.hpp>
#include <emerald/http/request.hpp>
#include <emerald/http/response.hpp>
#include <emerald/http/router.hpp>

#include <emerald/version.hpp>

#include <boost/asio/awaitable.hpp>

#include <gtest/gtest.h>

#include <array>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../support/test_helpers.hpp"

namespace asio = boost::asio;
namespace http = emerald::http;

TEST(Http, VersionMatchesCMake) {
  EXPECT_EQ(emerald::major(), EMERALD_VERSION_MAJOR);
  EXPECT_EQ(emerald::packed(),
            EMERALD_VERSION_MAJOR * 10000 + EMERALD_VERSION_MINOR * 100 + EMERALD_VERSION_PATCH);
  EXPECT_STREQ(emerald::version().string, EMERALD_VERSION);
}

TEST(Http, RequestViewsHeaders) {
  std::array<http::header_view, 1> headers{{{"x-test", "yes"}}};
  http::request req("GET", "/a", "body", headers);
  EXPECT_EQ(req.header("x-test"), "yes");
  EXPECT_EQ(req.header("missing"), "");
  EXPECT_EQ(req.body(), "body");
}

TEST(Http, ResponseOwnsBody) {
  auto res = http::response::text("hello");
  EXPECT_EQ(res.status(), 200);
  EXPECT_EQ(res.body(), "hello");
}

TEST(Http, RouterStaticAndParam) {
  http::router router;
  router.get("/users/{id}", [](http::request const &req) -> asio::awaitable<http::response> {
    co_return http::response::text(std::string(req.param("id")));
  });
  auto out = emerald::test::block_on(router.dispatch(http::request("GET", "/users/42")));
  EXPECT_EQ(out.status(), 200);
  EXPECT_EQ(out.body(), "42");
}

TEST(Http, RouterWildcardAndMethodIndex) {
  http::router router;
  router.get("/files/*", [](http::request const &) -> asio::awaitable<http::response> {
    co_return http::response(200);
  });
  router.post("/files/*", [](http::request const &) -> asio::awaitable<http::response> {
    co_return http::response(201);
  });
  EXPECT_EQ(emerald::test::block_on(router.dispatch(http::request("GET", "/files/a/b"))).status(),
            200);
  EXPECT_EQ(emerald::test::block_on(router.dispatch(http::request("POST", "/files/a/b"))).status(),
            201);
  EXPECT_EQ(emerald::test::block_on(router.dispatch(http::request("PUT", "/files/a/b"))).status(),
            404);
}

TEST(Http, MiddlewareChainOrder) {
  http::router router;
  std::vector<std::string> order;
  router.use([&](http::context const &ctx,
                 http::next_type const &next) -> asio::awaitable<http::response> {
    order.push_back("before");
    auto out = co_await next(ctx);
    order.push_back("after");
    co_return out;
  });
  router.get("/x", [&](http::request const &) -> asio::awaitable<http::response> {
    order.push_back("handler");
    co_return http::response(200);
  });
  emerald::test::block_on(router.dispatch(http::request("GET", "/x")));
  EXPECT_EQ(order, (std::vector<std::string>{"before", "handler", "after"}));
}
