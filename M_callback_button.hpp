#include "pico/stdlib.h"
#include "M_uart.hpp"

#ifndef M_callback_button_HPP
#define M_callback_button_HPP

class M_callback_button {
public:
  M_callback_button(uint, M_uart*, void (*cb)(M_uart*));

private:
  const uint pin;
  M_uart* uart_instance;
  static M_callback_button* instance;
  static void trampoline_callback(uint gpio, uint32_t events);
  void gpio_callback(uint gpio, uint32_t events);
  void (*button_cb_fn)(M_uart*);
};

#endif
