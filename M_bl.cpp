#include "hardware/gpio.h"

#include "M_bl.hpp"
#include "M_connection.hpp"  // Do I need this?

M_bl::M_bl(uint pin_number, M_uart* uart_inst) : connection_pin(pin_number), uart_instance(uart_inst) {
  instance = this;  // static instance pointer

  gpio_init(connection_pin);
  gpio_set_dir(connection_pin, GPIO_IN);

  irq_set_priority(connection_pin, 0);
  gpio_set_irq_enabled_with_callback(connection_pin, GPIO_IRQ_EDGE_FALL, true, trampoline_callback);
  //gpio_set_irq_enabled(connection_pin, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);
  //gpio_set_irq_callback(trampoline_callback);
  
  //irq_set_enabled(IO_IRQ_BANK0, true);
  
  conn = new M_connection();
  uart_instance->set_buffer_process(&M_connection::buffer_process, conn);
}

M_bl* M_bl::instance = nullptr;

void M_bl::trampoline_callback(uint gpio, uint32_t events) {
  instance->gpio_callback(gpio, events);  // Forward to the actual method
}

void M_bl::gpio_callback(uint gpio, uint32_t events) {
  if (gpio == connection_pin && (events & GPIO_IRQ_EDGE_FALL)) {
    //printf("\n|BL -> 0|");
    const char * conn_cmd = conn->next_step();
    if (conn_cmd != NULL){
      uart_instance->write(conn_cmd);
    }
  } else  if (gpio == 12 && (events & GPIO_IRQ_EDGE_FALL)) {
    uart_instance->write("AT+HOSTEN0");
    conn->step = 5;
  } else  if (gpio == 13 && (events & GPIO_IRQ_EDGE_FALL)) {
    uart_instance->write("AT+HOSTEN1");
    conn->step = 5;
  } else  if (gpio == 14 && (events & GPIO_IRQ_EDGE_FALL)) {
    uart_instance->write("AT+SCAN1");
    conn->step = 5;
  } else  if (gpio == 15 && (events & GPIO_IRQ_EDGE_FALL)) {
    uart_instance->write("AT+RST");
    conn->step = 0;
  }
}