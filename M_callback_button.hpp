#include "pico/stdlib.h"

#ifndef M_callback_button_HPP
#define M_callback_button_HPP

class M_callback_button {
public:
  M_callback_button(uint pin_number, void (*callback_function)());

private:
  const uint pin;
  void (*callback)();
  static M_callback_button* instance;
  static void trampoline_callback(uint gpio, uint32_t events);
  void gpio_callback(uint gpio, uint32_t events);
};

#endif
