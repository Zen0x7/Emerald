#pragma once

#include <array>
#include <cstddef>
#include <span>
#include <string_view>

namespace emerald::detail {
struct request_access;
}

namespace emerald::http {

struct header_view {
  std::string_view name;
  std::string_view value;
};

struct param_view {
  std::string_view key;
  std::string_view value;
};

// Pure views: the connection buffer owns the bytes and outlives every co_await
// inside the handler. No std::string is built on the request path.
class request {
 public:
  // Útil para el test client: no red, solo vistas sobre buffers del caller.
  request() = default;
  request(std::string_view method, std::string_view path,
          std::string_view body = {},
          std::span<const header_view> headers = {}) noexcept;

  std::string_view method() const noexcept { return method_; }
  std::string_view path() const noexcept { return path_; }
  std::string_view body() const noexcept { return body_; }

  std::string_view header(std::string_view name) const noexcept;
  std::string_view param(std::string_view key) const noexcept;

  std::size_t param_count() const noexcept { return param_count_; }

 private:
  friend struct emerald::detail::request_access;

  std::string_view method_{};
  std::string_view path_{};
  std::string_view body_{};
  std::span<const header_view> headers_{};
  std::array<param_view, 8> params_{};
  std::size_t param_count_ = 0;
};

}  // namespace emerald::http
