#pragma once

#include <memory_resource>

namespace emerald::core {

// Arena por conexión: elimina new/free por request y mejora localidad.
class arena {
 public:
  arena() = default;
  explicit arena(std::pmr::memory_resource* upstream) noexcept
      : resource_(upstream) {}

  std::pmr::memory_resource* resource() noexcept { return &resource_; }

 private:
  std::pmr::monotonic_buffer_resource resource_{};
};

}  // namespace emerald::core
