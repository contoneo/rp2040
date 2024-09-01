#include "pico/stdlib.h"
#include "M_uart.hpp"

#ifndef M_BL_HPP
#define M_BL_HPP

class M_bl {
public:
  M_bl(uint, M_uart*);
  M_uart* uart_instance;
  const uint connection_pin;

private:
  static M_bl* instance;
  static void trampoline_callback(uint gpio, uint32_t events);
  void gpio_callback(uint gpio, uint32_t events);
};

#endif
