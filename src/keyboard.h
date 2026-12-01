#pragma once

#include "registers.h"
#include <vector>
#include <string>
#include <memory>


struct KeyMapping {
  std::string label;
  int keycode;
  uint8_t key;
};

class Keyboard {
public:
  explicit Keyboard(Registers& regs);

  void initialize();
  void update();
  void draw();

private:
  Registers& regs_;
  std::vector<KeyMapping> mapping;
};
