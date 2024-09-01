#include "pico/stdlib.h"
#include "M_uart.hpp"

#ifndef M_BL_HPP
#define M_BL_HPP

class M_bl {
public:
  M_bl(uint, M_uart*);
  M_uart* uart_instance;
  const uint connection_pin;
};

#endif
