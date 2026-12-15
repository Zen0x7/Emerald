#pragma once

#include <memory>
#include <span>
#include <string_view>

#include <emerald/core/inplace_function.hpp>

namespace emerald::cli {

class app {
 public:
  using command_type =
      core::inplace_function<int(std::span<const std::string_view>)>;

  app();
  ~app();
  app(app&&) noexcept;
  app& operator=(app&&) noexcept;
  app(const app&) = delete;
  app& operator=(const app&) = delete;

  void add_command(std::string_view name, command_type cmd);

  int run(int argc, char** argv);

 private:
  struct impl;
  std::unique_ptr<impl> impl_;
};

}  // namespace emerald::cli
