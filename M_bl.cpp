#include <stdio.h>

#include "M_bl.hpp"
#include "hardware/gpio.h"
#include "M_uart.hpp"

M_bl::M_bl(uint pin_number, M_uart* uart_inst) : connection_pin(pin_number), uart_instance(uart_inst) {
  instance = this;  // Set the static instance pointer

  gpio_init(connection_pin);
  gpio_set_dir(connection_pin, GPIO_IN);

  gpio_set_irq_enabled_with_callback(connection_pin, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true, trampoline_callback);
}

M_bl* M_bl::instance = nullptr;

void M_bl::trampoline_callback(uint gpio, uint32_t events) {
  instance->gpio_callback(gpio, events);  // Forward to the actual method
}

void M_bl::gpio_callback(uint gpio, uint32_t events) {
  if (gpio == connection_pin && (events & GPIO_IRQ_EDGE_FALL)) {
    printf("BL -> 0\n");
  } else if (gpio == connection_pin && (events & GPIO_IRQ_EDGE_RISE)) {
    printf("BL -> 1\n");
  } else if (gpio == 12 && (events & GPIO_IRQ_EDGE_FALL)) {
    uart_instance->write("AT+HOSTEN0");
  } else if (gpio == 13 && (events & GPIO_IRQ_EDGE_FALL)) {
    uart_instance->write("AT+HOSTEN1");
  } else if (gpio == 14 && (events & GPIO_IRQ_EDGE_FALL)) {
    uart_instance->write("AT+SCAN1");
  } else if (gpio == 15 && (events & GPIO_IRQ_EDGE_FALL)) {
    uart_instance->write("AT+RST");
  }
}