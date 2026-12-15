#include <emerald/http/request.hpp>
#include <emerald/http/response.hpp>
#include <emerald/http/router.hpp>

#include <boost/asio/awaitable.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/io_context.hpp>

#include <chrono>
#include <cstdint>
#include <exception>
#include <iostream>
#include <string>

int main() {
  constexpr int kRoutes = 100;
  constexpr int kIterations = 200000;

  emerald::http::router router;
  for (int i = 0; i < kRoutes; ++i) {
    router.get("/users/" + std::to_string(i) + "/items/{item}",
               [](emerald::http::request) -> boost::asio::awaitable<emerald::http::response> {
                 co_return emerald::http::response(200);
               });
  }

  boost::asio::io_context io;
  auto const start = std::chrono::steady_clock::now();
  int failures = 0;

  boost::asio::co_spawn(
      io,
      [&]() -> boost::asio::awaitable<void> {
        for (int i = 0; i < kIterations; ++i) {
          auto out = co_await router.dispatch(emerald::http::request("GET", "/users/99/items/7"));
          if (out.status() != 200)
            ++failures;
        }
      },
      [](std::exception_ptr e) {
        if (e != nullptr)
          std::rethrow_exception(e);
      });
  io.run();

  auto const elapsed = std::chrono::steady_clock::now() - start;
  auto const ns = std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count();
  std::cout << "router bench: " << kRoutes << " routes, " << kIterations << " lookups, "
            << (static_cast<double>(ns) / kIterations) << " ns/op, failures=" << failures << '\n';
  return failures == 0 ? 0 : 1;
}
