#pragma once

#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace emerald::http {

class response {
 public:
  explicit response(int status = 200) noexcept : status_(status) {}

  // Fase 1 owns the serialized body once. Fase 2 moves this to a PMR-backed
  // boost::json::value with zero intermediate copies.
  static response json(std::string_view serialized) {
    response r(200);
    r.body_.assign(serialized.data(), serialized.size());
    r.set_header("content-type", "application/json");
    return r;
  }

  static response text(std::string_view text) {
    response r(200);
    r.body_.assign(text.data(), text.size());
    r.set_header("content-type", "text/plain");
    return r;
  }

  int status() const noexcept { return status_; }
  std::string_view body() const noexcept { return body_; }
  std::string&& take_body() && noexcept { return std::move(body_); }

  // Header views must have static lifetime (literals or owned data).
  void set_header(std::string_view name, std::string_view value) {
    headers_.emplace_back(name, value);
  }

  std::span<const std::pair<std::string_view, std::string_view>> headers()
      const noexcept {
    return headers_;
  }

 private:
  int status_ = 200;
  std::string body_;
  std::vector<std::pair<std::string_view, std::string_view>> headers_;
};

}  // namespace emerald::http
