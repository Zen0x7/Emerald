#include <emerald/http/router.hpp>

#include "request_access.hpp"

#include <array>
#include <string>
#include <utility>
#include <vector>

namespace emerald::http {
namespace {

constexpr std::size_t kMaxSegments = 16;

struct segments {
  std::array<std::string_view, kMaxSegments> items{};
  std::size_t count = 0;
};

segments split(std::string_view s) noexcept {
  segments out;
  while (!s.empty() && s.front() == '/') s.remove_prefix(1);
  while (!s.empty() && s.back() == '/') s.remove_suffix(1);
  while (!s.empty() && out.count < kMaxSegments) {
    auto pos = s.find('/');
    auto part = s.substr(0, pos);
    if (!part.empty()) out.items[out.count++] = part;
    if (pos == std::string_view::npos) break;
    s.remove_prefix(pos + 1);
  }
  return out;
}

}  // namespace

struct router::impl {
  struct route {
    std::string method;
    std::string pattern;
    handler_type handler;
  };

  std::vector<route> routes;

  route const* find(std::string_view method, std::string_view path,
                    request& req) const noexcept {
    auto const path_parts = split(path);
    for (auto const& r : routes) {
      if (r.method != method) continue;
      auto const pattern_parts = split(r.pattern);
      if (pattern_parts.count != path_parts.count) continue;

      bool matched = true;
      std::size_t n = 0;
      for (std::size_t i = 0; i < pattern_parts.count; ++i) {
        auto const seg = pattern_parts.items[i];
        if (seg.size() > 2 && seg.front() == '{' && seg.back() == '}') {
          if (n >= detail::request_access::param_capacity()) {
            matched = false;
            break;
          }
          detail::request_access::set_param(
              req, n++, {seg.substr(1, seg.size() - 2), path_parts.items[i]});
        } else if (seg != path_parts.items[i]) {
          matched = false;
          break;
        }
      }
      if (matched) {
        detail::request_access::set_param_count(req, n);
        return &r;
      }
    }
    return nullptr;
  }
};

router::router() : impl_(std::make_unique<impl>()) {}
router::~router() = default;
router::router(router&&) noexcept = default;
router& router::operator=(router&&) noexcept = default;

void router::add_route(std::string_view method, std::string_view path,
                       handler_type h) {
  impl_->routes.push_back(
      {std::string(method), std::string(path), std::move(h)});
}

bool router::match(std::string_view method, std::string_view path,
                   request& req) const {
  return impl_->find(method, path, req) != nullptr;
}

boost::asio::awaitable<response> router::dispatch(request const& req) const {
  request view = req;
  auto const* r = impl_->find(view.method(), view.path(), view);
  if (r == nullptr) co_return response(404);
  co_return co_await r->handler(view);
}

request::request(std::string_view method, std::string_view path,
                 std::string_view body,
                 std::span<const header_view> headers) noexcept
    : method_(method), path_(path), body_(body), headers_(headers) {}

std::string_view request::header(std::string_view name) const noexcept {
  for (auto const& h : headers_) {
    if (h.name == name) return h.value;
  }
  return {};
}

std::string_view request::param(std::string_view key) const noexcept {
  for (std::size_t i = 0; i < param_count_; ++i) {
    if (params_[i].key == key) return params_[i].value;
  }
  return {};
}

}  // namespace emerald::http
