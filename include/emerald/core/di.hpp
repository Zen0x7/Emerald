#pragma once

#include <cstddef>
#include <memory>
#include <typeinfo>
#include <utility>
#include <vector>

namespace emerald::core {

// Service container mínimo: type-erasure con un vector contiguo, sin map.
class container {
 public:
  template <class Service, class Impl, class... Args>
  void register_service(Args&&... args) {
    services_.push_back(
        {typeid(Service).hash_code(),
         std::make_shared<Impl>(std::forward<Args>(args)...)});
  }

  template <class Service>
  Service* get() noexcept {
    auto const key = typeid(Service).hash_code();
    for (auto const& s : services_) {
      if (s.key == key) return static_cast<Service*>(s.value.get());
    }
    return nullptr;
  }

 private:
  struct entry {
    std::size_t key;
    std::shared_ptr<void> value;
  };
  std::vector<entry> services_;
};

}  // namespace emerald::core
