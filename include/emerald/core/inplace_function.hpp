#pragma once

#include <cstddef>
#include <functional>
#include <new>
#include <type_traits>
#include <utility>

namespace emerald::core {

// Type-erased callable with small-buffer optimization: no heap, no std::function
// double indirection in the request path. Move-only on purpose.
template <class Signature, std::size_t Capacity = 128>
class inplace_function;

template <class R, class... Args, std::size_t Capacity>
class inplace_function<R(Args...), Capacity> {
  using invoke_fn = R (*)(void*, Args&&...);
  using destroy_fn = void (*)(void*);
  using move_fn = void (*)(void*, void*);

  alignas(std::max_align_t) std::byte storage_[Capacity]{};
  invoke_fn invoke_ = nullptr;
  destroy_fn destroy_ = nullptr;
  move_fn move_ = nullptr;

  template <class F>
  static R invoke(void* p, Args&&... args) {
    return std::invoke(*static_cast<F*>(p), std::forward<Args>(args)...);
  }
  template <class F>
  static void destroy(void* p) {
    static_cast<F*>(p)->~F();
  }
  template <class F>
  static void move_to(void* dst, void* src) {
    ::new (dst) F(std::move(*static_cast<F*>(src)));
    destroy<F>(src);
  }

 public:
  inplace_function() noexcept = default;

  template <class F, class D = std::decay_t<F>,
            std::enable_if_t<!std::is_same_v<D, inplace_function> &&
                                 std::is_invocable_r_v<R, D&, Args...> &&
                                 sizeof(D) <= Capacity,
                             int> = 0>
  inplace_function(F&& f) noexcept {
    ::new (storage_) D(std::forward<F>(f));
    invoke_ = &invoke<D>;
    destroy_ = &destroy<D>;
    move_ = &move_to<D>;
  }

  inplace_function(inplace_function&& other) noexcept {
    if (other.invoke_) {
      other.move_(storage_, other.storage_);
      invoke_ = other.invoke_;
      destroy_ = other.destroy_;
      move_ = other.move_;
      other.invoke_ = nullptr;
    }
  }

  inplace_function& operator=(inplace_function&& other) noexcept {
    if (this != &other) {
      reset();
      if (other.invoke_) {
        other.move_(storage_, other.storage_);
        invoke_ = other.invoke_;
        destroy_ = other.destroy_;
        move_ = other.move_;
        other.invoke_ = nullptr;
      }
    }
    return *this;
  }

  inplace_function(const inplace_function&) = delete;
  inplace_function& operator=(const inplace_function&) = delete;

  ~inplace_function() { reset(); }

  explicit operator bool() const noexcept { return invoke_ != nullptr; }

  R operator()(Args... args) const {
    return invoke_(const_cast<void*>(static_cast<const void*>(storage_)),
                   std::forward<Args>(args)...);
  }

 private:
  void reset() noexcept {
    if (destroy_) {
      destroy_(storage_);
      invoke_ = nullptr;
      destroy_ = nullptr;
      move_ = nullptr;
    }
  }
};

}  // namespace emerald::core
