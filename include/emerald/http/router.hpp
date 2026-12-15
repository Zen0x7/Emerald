#pragma once

#include <boost/asio/awaitable.hpp>
#include <memory>
#include <string_view>

#include <emerald/core/inplace_function.hpp>
#include <emerald/http/middleware.hpp>
#include <emerald/http/request.hpp>
#include <emerald/http/response.hpp>

namespace emerald::http {

// Pimpl: Beast/flat-map machinery lives in router.cpp, never in this header.
class router {
 public:
  using handler_type =
      core::inplace_function<boost::asio::awaitable<response>(request const&)>;

  router();
  ~router();
  router(router&&) noexcept;
  router& operator=(router&&) noexcept;
  router(const router&) = delete;
  router& operator=(const router&) = delete;

  void add_route(std::string_view method, std::string_view path, handler_type h);
  void use(middleware_type m);

  void get(std::string_view path, handler_type h) { add_route("GET", path, std::move(h)); }
  void post(std::string_view path, handler_type h) { add_route("POST", path, std::move(h)); }
  void put(std::string_view path, handler_type h) { add_route("PUT", path, std::move(h)); }
  void del(std::string_view path, handler_type h) { add_route("DELETE", path, std::move(h)); }

  // Returns false when no route matches. On success fills the request views.
  bool match(std::string_view method, std::string_view path, request& req) const;

  // Matches and invokes the handler through the middleware chain.
  boost::asio::awaitable<response> dispatch(context const& ctx) const;
  boost::asio::awaitable<response> dispatch(request const& req) const;

 private:
  struct impl;
  std::unique_ptr<impl> impl_;
};

}  // namespace emerald::http
