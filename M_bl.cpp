#include "M_bl.hpp"
#include "hardware/gpio.h"
#include "M_uart.hpp"

M_bl::M_bl(uint pin_number, M_uart* uart_inst) : connection_pin(pin_number), uart_instance(uart_inst) {
  gpio_init(connection_pin);
  gpio_set_dir(connection_pin, GPIO_IN);
}