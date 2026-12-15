#pragma once

#include <cstddef>
#include <ranges>
#include <span>

namespace emerald::core {

// Vistas lazy sobre datos existentes: cero copias, composición estilo Laravel.
template <class T>
class collection {
 public:
  explicit collection(std::span<T const> data) noexcept : data_(data) {}

  template <class Pred>
  auto where(Pred pred) const noexcept {
    return data_ | std::views::filter(pred);
  }

  template <class Fn>
  auto map(Fn fn) const noexcept {
    return data_ | std::views::transform(fn);
  }

  auto take(std::size_t n) const noexcept {
    return data_ | std::views::take(n);
  }

  auto all() const noexcept { return data_; }

 private:
  std::span<T const> data_;
};

}  // namespace emerald::core
