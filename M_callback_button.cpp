#include "M_callback_button.hpp"
#include "hardware/gpio.h"
#include "M_uart.hpp"
#include "pico/stdlib.h"

M_callback_button::M_callback_button(uint pin_number, M_uart* uart_inst, void (*cb_fn)(M_uart*)) : 
    pin(pin_number), uart_instance(uart_inst), button_cb_fn(cb_fn) {
  instance = this;  // Set the static instance pointer

  gpio_init(pin);
  gpio_set_dir(pin, GPIO_IN);
  gpio_pull_up(pin);

  gpio_set_irq_enabled_with_callback(pin, GPIO_IRQ_EDGE_FALL, true, trampoline_callback);
}

M_callback_button* M_callback_button::instance = nullptr;

void M_callback_button::trampoline_callback(uint gpio, uint32_t events) {
  instance->gpio_callback(gpio, events);  // Forward to the actual method
}

void M_callback_button::gpio_callback(uint gpio, uint32_t events) {
  if (gpio == pin && (events & GPIO_IRQ_EDGE_FALL)) {
    button_cb_fn(uart_instance);
  }
}