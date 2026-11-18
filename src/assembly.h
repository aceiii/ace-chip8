#pragma once

#include "registers.h"

class AssemblyViewer {
public:
  AssemblyViewer(const Registers* regs);

  void initialize();
  void draw();
  void cleanup();

private:
  [[nodiscard]] std::string disassembled_instruction(uint16_t instr) const;
  bool auto_scroll = true;

  const Registers* regs_ = nullptr;
};
