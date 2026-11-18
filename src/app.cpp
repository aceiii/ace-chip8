#include "app.hpp"
#include <spdlog/spdlog.h>
#include <magic_enum/magic_enum.hpp>


static bool set_logging_level(const std::string &level_name) {
  auto level = magic_enum::enum_cast<spdlog::level::level_enum>(level_name);
  if (level.has_value()) {
    spdlog::set_level(level.value());
    return true;
  }
  return false;
}

App::App(Args&& args)
  : args_{std::move(args)}, regs_{}, interpreter_ {&regs_}, interface_ {&regs_, &interpreter_}
{
  set_logging_level(args.log_level);

  interface_.initialize();
  interpreter_.initialize();
}

App::~App() {
  interface_.cleanup();
  interpreter_.cleanup();
}

void App::Run() {
  do {
    interpreter_.update();
  } while (!interface_.update());
}
