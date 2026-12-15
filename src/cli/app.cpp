#include <emerald/cli/app.hpp>

#include <boost/program_options.hpp>

#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

namespace po = boost::program_options;

namespace emerald::cli {

struct app::impl {
  struct command {
    std::string name;
    command_type fn;
  };
  std::vector<command> commands;

  command const* find(std::string_view name) const noexcept {
    for (auto const& c : commands) {
      if (c.name == name) return &c;
    }
    return nullptr;
  }
};

app::app() : impl_(std::make_unique<impl>()) {}
app::~app() = default;
app::app(app&&) noexcept = default;
app& app::operator=(app&&) noexcept = default;

void app::add_command(std::string_view name, command_type cmd) {
  impl_->commands.push_back({std::string(name), std::move(cmd)});
}

int app::run(int argc, char** argv) {
  po::options_description desc("Emerald commands");
  desc.add_options()("help,h", "show help")(
      "command,c", po::value<std::string>(), "command name")(
      "args,a", po::value<std::vector<std::string>>()->composing(),
      "command args");

  po::variables_map vm;
  po::store(po::parse_command_line(argc, argv, desc), vm);
  po::notify(vm);

  if (vm.count("help") != 0U || !vm.count("command")) {
    std::cout << desc << '\n';
    return 0;
  }

  auto const name = vm["command"].as<std::string>();
  auto const* cmd = impl_->find(name);
  if (cmd == nullptr) {
    std::cerr << "unknown command: " << name << '\n';
    return 2;
  }

  std::vector<std::string_view> args;
  if (vm.count("args") != 0U) {
    auto const& stored = vm["args"].as<std::vector<std::string>>();
    args.reserve(stored.size());
    for (auto const& s : stored) args.emplace_back(s);
  }
  return cmd->fn(args);
}

}  // namespace emerald::cli
