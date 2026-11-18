#include "interpreter.h"
#include "random.h"

#include <vector>
#include <optional>
#include <spdlog/spdlog.h>
#include <utility>

Interpreter::Interpreter(Registers* regs)
    : regs_{regs} {}

void Interpreter::initialize() {
  timer.reset();
  reset();

  spdlog::info("Initialized interpreter");
}

void Interpreter::update() {
  update_keyboard();

  double update_frequency = 1.0 / static_cast<double>(update_play_rate);

  double dt = timer.duration();
  timer.reset();

  update_timers(dt);

  if (playing) {
    last_update += dt;

    while (last_update > update_frequency) {
      step();
      last_update -= update_frequency;
    }
  } else {
    last_update = 0;
  }
}

void Interpreter::cleanup() { spdlog::info("Cleaning up interpreter"); }

void Interpreter::load_rom_bytes(const std::vector<uint8_t> &bytes) {
  std::copy(bytes.begin(), bytes.end(), regs_->mem.begin() + kRomStartIndex);
}

void Interpreter::reset() {
  regs_->reset();

  regs_->pc = 0x200;
  init_font_sprites();
}

void Interpreter::play() {
  spdlog::debug("Playing.");
  playing = true;
}

void Interpreter::stop() {
  spdlog::debug("Stopping.");
  playing = false;
}

bool Interpreter::is_playing() const { return playing; }

void Interpreter::step() {
  uint8_t instr_hi = regs_->mem[regs_->pc];
  uint8_t instr_lo = regs_->mem[regs_->pc + 1];

  regs_->pc += 2;

  uint16_t instr = instr_lo | (instr_hi << 8);
  uint8_t first = instr_hi >> 4;
  uint8_t x = instr_hi & 0xf;
  uint8_t y = instr_lo >> 4;
  uint8_t n = instr & 0xf;
  uint8_t nn = instr_lo;
  uint16_t nnn = (instr_lo | (instr_hi << 8)) & 0xfff;

  switch (first) {
  case 0x0:
    if (instr == 0x00e0) {
      // clear screen
      screen_clear();
    } else if (instr == 0x00ee) {
      // returns from subroutine
      regs_->pc = stack_pop();
    } else {
      // call machine routine at NNN
      // unimplemented
      spdlog::warn("Unimplemented instruction 0x{:04x}", nnn);
    }
    break;
  case 0x1:
    // jumps to address NNN
    regs_->pc = nnn;
    break;
  case 0x2:
    // calls subroutine at NNN
    stack_push(regs_->pc);
    regs_->pc = nnn;
    break;
  case 0x3:
    // skips next instruction if VX == NN
    if (regs_->v[x] == nn) {
      regs_->pc += 2;
    }
    break;
  case 0x4:
    // skips next instruction if VX != NN
    if (regs_->v[x] != nn) {
      regs_->pc += 2;
    }
    break;
  case 0x5:
    // skips next instruction if VX == VY
    if (regs_->v[x] == regs_->v[y]) {
      regs_->pc += 2;
    }
    break;
  case 0x6:
    // sets VX to NN
    regs_->v[x] = nn;
    break;
  case 0x7:
    // adds NN to VX (carry flag not changed)
    regs_->v[x] += nn;
    break;
  case 0x8:
    switch (n) {
    case 0x0:
      // sets VX to VY
      regs_->v[x] = regs_->v[y];
      break;
    case 0x1:
      // sets VX to VX | VY
      regs_->v[x] |= regs_->v[y];
      regs_->v[0xf] = 0;
      break;
    case 0x2:
      // sets VX to VX & VY
      regs_->v[x] &= regs_->v[y];
      regs_->v[0xf] = 0;
      break;
    case 0x3:
      // sets VX to VX xor VY
      regs_->v[x] ^= regs_->v[y];
      regs_->v[0xf] = 0;
      break;
    case 0x4:
      // adds VY to VX, set VF to 1 if overflow else 0
      {
        uint16_t val = regs_->v[x] + regs_->v[y];
        regs_->v[x] = val & 0xff;
        regs_->v[0xf] = val >> 8;
      }
      break;
    case 0x5:
      // subtract VY from VX, set VF to 0 if underflow else 1
      {
        uint8_t result = regs_->v[x] >= regs_->v[y] ? 1 : 0;
        regs_->v[x] -= regs_->v[y];
        regs_->v[0xf] = result;
      }
      break;
    case 0x6:
      // store LSB of VX in VF, right shift VX by 1
      {
        regs_->v[x] = regs_->v[y];
        uint8_t lsb = regs_->v[x] & 0x1;
        regs_->v[x] >>= 1;
        regs_->v[0xf] = lsb;
      }
      break;
    case 0x7:
      // sets VX to VY - VX, set VF to 0 if underflow else 1
      regs_->v[x] = regs_->v[y] - regs_->v[x];
      regs_->v[0xf] = regs_->v[y] >= regs_->v[x] ? 1 : 0;
      break;
    case 0xe:
      // store MSB of VX in VF, left shift VX by 1
      {
        regs_->v[x] = regs_->v[y];
        uint8_t msb = (regs_->v[x] & 0x8) >> 3;
        regs_->v[x] <<= 1;
        regs_->v[0xf] = msb;
      }
      break;
    default:
      spdlog::warn("Invalid instruction: {:x}", instr);
    }
    break;
  case 0x9:
    // skips next instruction if VX != VY
    if (regs_->v[x] != regs_->v[y]) {
      regs_->pc += 2;
    }
    break;
  case 0xa:
    // sets I to NNN
    regs_->i = nnn;
    break;
  case 0xb:
    // jumps to address NNN + V0
    regs_->pc = nnn + regs_->v[0];
    // TODO: CHIP-48 & SUPER-CHIP - BXNN jump to XNN + VX
    break;
  case 0xc:
    // sets VX to rand() & NN
    regs_->v[x] = random_byte() & nn;
    break;
  case 0xd:
    // draws sprite at coord (VX, VY)
    screen_draw_sprite(regs_->v[x], regs_->v[y], n);
    break;
  case 0xe:
    switch (nn) {
    case 0x9e:
      // skips next instruction if key stored in VX is pressed
      if (is_key_pressed(regs_->v[x])) {
        regs_->pc += 2;
      }
      break;
    case 0xa1:
      // skips next instruction if key stored in VX is not pressed
      if (!is_key_pressed(regs_->v[x])) {
        regs_->pc += 2;
      }
      break;
    default:
      spdlog::warn("Invalid instruction: {:x}", instr);
    }
    break;
  case 0xf: {
    switch (nn) {
    case 0x07:
      // sets VX to delay timer
      regs_->v[x] = regs_->dt;
      break;
    case 0x0a:
      // wait for keypress, store in VX
      {
        auto key = get_pressed_key();
        if (!key.has_value()) {
          regs_->pc -= 2;
        } else {
          spdlog::debug("Key pressed: {}", key.value());
          regs_->v[x] = key.value();
        }
      }
      break;
    case 0x15:
      // set delay timer to VX
      regs_->dt = regs_->v[x];
      break;
    case 0x18:
      // set sound timer to VX
      regs_->st = regs_->v[x];
      break;
    case 0x1e:
      // adds VX to I, VF unchanged
      regs_->i += regs_->v[x];
      break;
    case 0x29:
      // sets I to for sprite character in VX
      regs_->i = get_font_sprite_addr(regs_->v[x]);
      break;
    case 0x33:
      // stores BCD repr of VX at address I
      {
        int i = regs_->i;
        uint8_t val = regs_->v[x];
        regs_->mem[i] = val / 100;
        regs_->mem[i + 1] = (val / 10) % 10;
        regs_->mem[i + 2] = val % 10;
      }
      break;
    case 0x55:
      // stores V0 to VX (inclusive) in memory starting at address I
      for (int xn = 0, i = regs_->i; xn <= x; i++, xn++) {
        regs_->mem[i] = regs_->v[xn];
        // classic chip-8 quirk:
        regs_->i += 1;
      }
      break;
    case 0x65:
      // fills V0 to VX (inclusive) with values from memory starting at I
      for (int xn = 0, i = regs_->i; xn <= x; xn++, i++) {
        regs_->v[xn] = regs_->mem[i];
        // classic chip-8 quirk:
        regs_->i += 1;
      }
      break;
    default:
      spdlog::warn("Invalid instruction: {:x}", instr);
    }
  } break;
  default:
    spdlog::warn("Invalid instruction: {:x}", instr);
  }
}

void Interpreter::update_timers(double dt) {
  last_tick += dt;

  while (last_tick > kTimerFrequency) {
    if (regs_->dt > 0) {
      regs_->dt -= 1;
    }
    if (regs_->st > 0) {
      regs_->st -= 1;
    }

    last_tick -= kTimerFrequency;
  }
}

void Interpreter::stack_push(uint16_t val) {
  spdlog::trace("Push stack: {}", val);
  uint8_t *sp = &regs_->mem[kStackPtrIndex];
  auto stack = reinterpret_cast<uint16_t *>(&regs_->mem[kStackStartIndex]);
  stack[(*sp)++] = val;

}

uint16_t Interpreter::stack_pop() {
  spdlog::trace("Pop stack");
  uint8_t *sp = &regs_->mem[kStackPtrIndex];
  auto stack = reinterpret_cast<uint16_t *>(&regs_->mem[kStackStartIndex]);
  return stack[--(*sp)];
}

void Interpreter::update_keyboard() {
  for (int key = 0; key < regs_->kbd.size(); key += 1) {
    if (key_down[key] && !regs_->kbd[key]) {
      key_released[key] = true;
      spdlog::debug("Key pressed: 0x{:02x}", key);
    } else {
      key_released[key] = false;
    }
  }
  key_down = regs_->kbd;
}

std::optional<uint8_t> Interpreter::get_pressed_key() {
  for (int key = 0; key < key_released.size(); key += 1) {
    if (key_released[key]) {
      return key;
    }
  }
  return std::nullopt;
}

bool Interpreter::is_key_pressed(uint8_t key) { return regs_->kbd[key]; }

void Interpreter::screen_clear() {
  spdlog::trace("Clear screen");
  for (int i = 0; i < regs_->screen.size(); i += 1) {
    regs_->screen[i] = false;
  }
}

void Interpreter::screen_draw_sprite(int x, int y, int n) {
  x = x % kScreenWidth;
  y = y % kScreenHeight;

  regs_->v[0xf] = 0;

  for (int j = 0; j < n; j += 1) {
    int sx = x + 8;
    int sy = y + j;
    uint8_t row = regs_->mem[regs_->i + j];

    if (sy >= kScreenHeight) {
      break;
    }

    for (int b = 0; b < 8; b += 1) {
      if (row & 1 && sx < kScreenWidth) {
        screen_flip_pixel_at(sx, sy);
      }

      row >>= 1;
      sx -= 1;
    }
  }
}

void Interpreter::screen_flip_pixel_at(int x, int y) {
  int idx = (y * kScreenWidth) + x;
  regs_->screen[idx] = !regs_->screen[idx];
  if (!regs_->screen[idx]) {
    regs_->v[0xf] = 1;
  }
}

void Interpreter::init_font_sprites() {
  uint16_t idx = kFontStartIndex;

  auto load_sprite = [&](std::array<uint8_t, 5> bytes) {
    for (int i = 0; i < 5; i += 1) {
      regs_->mem[idx++] = bytes[i];
    }
  };

  // 0
  load_sprite({0xf0, 0x90, 0x90, 0x90, 0xf0});

  // 1
  load_sprite({0x20, 0x60, 0x20, 0x20, 0x70});

  // 2
  load_sprite({0xf0, 0x10, 0xf0, 0x80, 0xf0});

  // 3
  load_sprite({0xf0, 0x10, 0xf0, 0x10, 0xf0});

  // 4
  load_sprite({0x90, 0x90, 0xf0, 0x10, 0x10});

  // 5
  load_sprite({0xf0, 0x80, 0xf0, 0x10, 0xf0});

  // 6
  load_sprite({0xf0, 0x80, 0xf0, 0x90, 0xf0});

  // 7
  load_sprite({0xf0, 0x10, 0x20, 0x40, 0x40});

  // 8
  load_sprite({0xf0, 0x90, 0xf0, 0x90, 0xf0});

  // 9
  load_sprite({0xf0, 0x90, 0xf0, 0x10, 0xf0});

  // A
  load_sprite({0xf0, 0x90, 0xf0, 0x90, 0x90});

  // B
  load_sprite({0xe0, 0x90, 0xe0, 0x90, 0xe0});

  // C
  load_sprite({0xf0, 0x80, 0x80, 0x80, 0xf0});

  // D
  load_sprite({0xe0, 0x90, 0x90, 0x90, 0xe0});

  // E
  load_sprite({0xf0, 0x80, 0xf0, 0x80, 0xf0});

  // F
  load_sprite({0xf0, 0x80, 0xf0, 0x80, 0x80});
}

uint16_t Interpreter::get_font_sprite_addr(uint8_t c) {
  return regs_->mem[kFontStartIndex + (c * 5)];
}
