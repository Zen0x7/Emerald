#include <emerald/http/router.hpp>

#include "request_access.hpp"

#include <boost/unordered/unordered_flat_map.hpp>

#include <array>
#include <deque>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace emerald::http {
namespace {

constexpr std::size_t kMaxSegments = 16;
constexpr std::size_t kMethodCount = 8;

enum class method_t : std::size_t {
  get = 0,
  post = 1,
  put = 2,
  del = 3,
  patch = 4,
  head = 5,
  options = 6,
  unknown = kMethodCount
};

method_t method_of(std::string_view m) noexcept {
  if (m == "GET") return method_t::get;
  if (m == "POST") return method_t::post;
  if (m == "PUT") return method_t::put;
  if (m == "DELETE") return method_t::del;
  if (m == "PATCH") return method_t::patch;
  if (m == "HEAD") return method_t::head;
  if (m == "OPTIONS") return method_t::options;
  return method_t::unknown;
}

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

bool is_param(std::string_view s) noexcept {
  return s.size() > 2 && s.front() == '{' && s.back() == '}';
}

// Solo se usa en el miss: en el hit no hay frame extra.
boost::asio::awaitable<response> not_found() {
  co_return response(404);
}

}  // namespace

struct router::impl {
  struct node {
    // View keys point into `patterns`, which is a deque: stable addresses.
    boost::unordered::unordered_flat_map<std::string_view,
                                         std::unique_ptr<node>>
        statics;
    std::unique_ptr<node> param_child;
    std::unique_ptr<node> wildcard_child;
    std::string_view param_name;
    bool terminal = false;
    handler_type handler;
  };

  std::array<std::unique_ptr<node>, kMethodCount> roots;
  std::deque<std::string> patterns;
  std::vector<middleware_type> middlewares;

  void insert(method_t method, std::string_view pattern, handler_type h) {
    auto const m = static_cast<std::size_t>(method);
    if (m >= kMethodCount) return;

    patterns.push_back(std::string(pattern));
    auto const stable = std::string_view(patterns.back());
    auto const parts = split(stable);
    auto* current = (roots[m] != nullptr) ? roots[m].get()
                                          : (roots[m] = std::make_unique<node>(),
                                             roots[m].get());

    for (std::size_t i = 0; i < parts.count; ++i) {
      auto const part = parts.items[i];
      if (is_param(part)) {
        if (current->param_child == nullptr) {
          current->param_child = std::make_unique<node>();
          current->param_child->param_name = part.substr(1, part.size() - 2);
        }
        current = current->param_child.get();
      } else if (part == "*") {
        if (current->wildcard_child == nullptr) {
          current->wildcard_child = std::make_unique<node>();
        }
        current = current->wildcard_child.get();
      } else {
        auto& child = current->statics[part];
        if (child == nullptr) child = std::make_unique<node>();
        current = child.get();
      }
    }
    current->terminal = true;
    current->handler = std::move(h);
  }

  handler_type const* find(node const* n, segments const& parts,
                           std::size_t idx,
                           std::array<param_view, 8>& params,
                           std::size_t& nparams) const noexcept {
    if (n == nullptr) return nullptr;
    if (idx == parts.count) return n->terminal ? &n->handler : nullptr;

    auto const part = parts.items[idx];
    // Static first: most specific wins.
    if (auto const it = n->statics.find(part); it != n->statics.end()) {
      if (auto* h = find(it->second.get(), parts, idx + 1, params, nparams)) {
        return h;
      }
    }
    // Then parameter, then wildcard (backtracking preserves correctness).
    if (n->param_child != nullptr && nparams < params.size()) {
      auto const saved = nparams;
      params[nparams++] = {n->param_child->param_name, part};
      if (auto* h = find(n->param_child.get(), parts, idx + 1, params,
                         nparams)) {
        return h;
      }
      nparams = saved;
    }
    if (n->wildcard_child != nullptr) {
      return find(n->wildcard_child.get(), parts, parts.count, params, nparams);
    }
    return nullptr;
  }

  handler_type const* find(method_t method, std::string_view path,
                           std::array<param_view, 8>& params,
                           std::size_t& nparams) const noexcept {
    auto const m = static_cast<std::size_t>(method);
    if (m >= kMethodCount || roots[m] == nullptr) return nullptr;
    return find(roots[m].get(), split(path), 0, params, nparams);
  }

  // Sin corutina: prepara la vista y devuelve el handler ya resuelto.
  handler_type const* prepare(request const& req, request& view) const
      noexcept {
    std::array<param_view, 8> params{};
    std::size_t nparams = 0;
    auto const* h = find(method_of(req.method()), req.path(), params, nparams);
    if (h == nullptr) return nullptr;

    view = req;
    for (std::size_t i = 0; i < nparams; ++i) {
      detail::request_access::set_param(view, i, params[i]);
    }
    detail::request_access::set_param_count(view, nparams);
    return h;
  }

  boost::asio::awaitable<response> dispatch_handler(
      request const& req) const {
    request view;
    auto const* h = prepare(req, view);
    if (h == nullptr) co_return response(404);
    co_return co_await (*h)(view);
  }

  static boost::asio::awaitable<response> run_chain(router const& r,
                                                    context const& ctx,
                                                    std::size_t i) {
    if (i == r.impl_->middlewares.size()) {
      co_return co_await r.impl_->dispatch_handler(ctx.req);
    }
    next_type next = [&r, &ctx, i](context const& c)
        -> boost::asio::awaitable<response> {
      return run_chain(r, c, i + 1);
    };
    co_return co_await r.impl_->middlewares[i](ctx, next);
  }
};

router::router() : impl_(std::make_unique<impl>()) {}
router::~router() = default;
router::router(router&&) noexcept = default;
router& router::operator=(router&&) noexcept = default;

void router::add_route(std::string_view method, std::string_view path,
                       handler_type h) {
  impl_->insert(method_of(method), path, std::move(h));
}

void router::use(middleware_type m) {
  impl_->middlewares.push_back(std::move(m));
}

bool router::match(std::string_view method, std::string_view path,
                   request& req) const {
  std::array<param_view, 8> params{};
  std::size_t nparams = 0;
  if (impl_->find(method_of(method), path, params, nparams) == nullptr) {
    return false;
  }
  for (std::size_t i = 0; i < nparams; ++i) {
    detail::request_access::set_param(req, i, params[i]);
  }
  detail::request_access::set_param_count(req, nparams);
  return true;
}

boost::asio::awaitable<response> router::dispatch(request const& req) const {
  // Fast path: sin middleware devolvemos el awaitable del handler directamente.
  // Un solo frame de corutina en vez de tres; cero asignaciones extra.
  if (impl_->middlewares.empty()) {
    request view;
    auto const* h = impl_->prepare(req, view);
    if (h == nullptr) return not_found();
    return (*h)(view);
  }
  return dispatch(context{req, nullptr, nullptr});
}

boost::asio::awaitable<response> router::dispatch(context ctx) const {
  co_return co_await impl_->run_chain(*this, ctx, 0);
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
