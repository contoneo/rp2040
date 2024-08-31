#include <cstdlib>  // For malloc
#include "pico/stdlib.h"
#include "hardware/uart.h"

#include "M_uart.hpp"


#define BAUD_RATE 115200  //tx - jdy-08
//#define BAUD_RATE 9600    //rx - jdy-23

M_uart::M_uart(uart_inst_t *uarti, void (*callback_function)(char*)) : 
    uart_id(uarti), tx_pin(20), rx_pin(21), buffer_size(100), cllbck_read_queue(callback_function) {
  instance = this;  // Set the static instance pointer
  uart_init(uart_id, BAUD_RATE);
  gpio_set_function(tx_pin, GPIO_FUNC_UART);
  gpio_set_function(rx_pin, GPIO_FUNC_UART);

  // Enable the UART interrupt
  irq_set_exclusive_handler(UART1_IRQ, trampoline_callback);
  irq_set_enabled(UART1_IRQ, true);

  // Enable the UART to generate interrupts when data is received
  uart_set_irq_enables(uart_id, true, false);  // Enable RX interrupt, disable TX interrupt
  
  buffer = (char*)malloc(sizeof(char) * buffer_size);
}

M_uart* M_uart::instance = nullptr;

void M_uart::trampoline_callback() {
  instance->m_uart_read_queue();  // Forward to the actual method
}

void M_uart::m_uart_read_queue() {
  size_t index = 0;
  while (index < buffer_size - 1 && uart_is_readable(uart_id)) {
    buffer[index++] = uart_getc(uart_id);
  }
  buffer[index] = '\0';
  cllbck_read_queue(buffer);
}

void M_uart::write(const char* val){
  uart_puts(uart_id, val);
}
