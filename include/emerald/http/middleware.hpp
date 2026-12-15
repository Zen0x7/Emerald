#pragma once

#include <boost/asio/awaitable.hpp>

#include <emerald/core/inplace_function.hpp>
#include <emerald/core/arena.hpp>
#include <emerald/http/request.hpp>
#include <emerald/http/response.hpp>

namespace emerald::http {

struct context {
  request const& req;
  core::arena* arena = nullptr;
  void* services = nullptr;
};

using next_type =
    core::inplace_function<boost::asio::awaitable<response>(context const&)>;

using middleware_type = core::inplace_function<
    boost::asio::awaitable<response>(context const&, next_type const&)>;

}  // namespace emerald::http
