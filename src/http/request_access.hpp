#pragma once

#include <cstddef>
#include <span>
#include <string_view>
#include <tuple>

#include <emerald/http/request.hpp>

namespace emerald::detail {

struct request_access {
  static void set(http::request& r, std::string_view method,
                  std::string_view path, std::string_view body,
                  std::span<const http::header_view> headers) noexcept {
    r.method_ = method;
    r.path_ = path;
    r.body_ = body;
    r.headers_ = headers;
  }

  static std::size_t param_capacity() noexcept {
    return std::tuple_size<decltype(http::request::params_)>::value;
  }

  static void set_param(http::request& r, std::size_t i,
                        http::param_view p) noexcept {
    r.params_[i] = p;
  }

  static void set_param_count(http::request& r, std::size_t n) noexcept {
    r.param_count_ = n;
  }
};

}  // namespace emerald::detail
