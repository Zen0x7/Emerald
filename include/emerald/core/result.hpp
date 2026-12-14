#pragma once

#include <optional>
#include <system_error>
#include <utility>

namespace emerald::core {

template <class T>
class result {
 public:
  result(T value) : value_(std::move(value)), ok_(true) {}
  result(std::error_code error) : error_(error), ok_(false) {}

  bool ok() const noexcept { return ok_; }
  explicit operator bool() const noexcept { return ok_; }

  T& value() & { return *value_; }
  T const& value() const& { return *value_; }
  T&& value() && { return std::move(*value_); }

  std::error_code error() const noexcept { return error_; }

 private:
  std::optional<T> value_;
  std::error_code error_{};
  bool ok_ = false;
};

}  // namespace emerald::core
