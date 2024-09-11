#include "M_bl.hpp"

#ifndef M_callback_button_HPP
#define M_callback_button_HPP

class M_callback_button {
public:
  M_callback_button(uint);

private:
  const uint pin;
  static void trampoline_callback(uint gpio, uint32_t events);
};

#endif
