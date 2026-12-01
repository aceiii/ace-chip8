#pragma once

#include <memory>

#include "args.hpp"
#include "registers.h"
#include "interface.h"
#include "interpreter.h"

class App final {
public:
  void Run(const Args& args);

private:
  Registers regs_{};
  Interpreter interpreter_{regs_};
  Interface interface_{regs_, interpreter_};
};
