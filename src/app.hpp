#pragma once

#include "args.hpp"
#include "registers.h"
#include "interface.h"
#include "interpreter.h"

class App final {
public:
  App() = delete;

  explicit App(Args&& args);
  ~App();

  void Run();

private:
  Args args_;
  Registers regs_;
  Interface interface_;
  Interpreter interpreter_;
};
