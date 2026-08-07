#include <stdio.h>
#include <cstdlib>  // For malloc
#include "pico/stdlib.h"
#include "hardware/uart.h"

#include "M_uart.hpp"
#include "M_connection.hpp"

#define BAUD_RATE 115200  //tx - jdy-08
//#define BAUD_RATE 9600    //rx - jdy-23

M_uart::M_uart(uart_inst_t *uarti, int tx, int rx) :
    uart_id(uarti), tx_pin(tx), rx_pin(rx), buffer_size(100) {
  instance = this;
  uart_init(uart_id, BAUD_RATE);
  gpio_set_function(tx_pin, GPIO_FUNC_UART);
  gpio_set_function(rx_pin, GPIO_FUNC_UART);

  // Enable the UART interrupt
  irq_set_exclusive_handler(UART1_IRQ, trampoline_callback);
  irq_set_enabled(UART1_IRQ, true);
  uart_set_irq_enables(uart_id, true, false);  // Enable RX interrupt, disable TX interrupt
  
  buffer = (char*)malloc(sizeof(char) * buffer_size);
}

M_uart* M_uart::instance = nullptr;

void M_uart::trampoline_callback() {
  instance->m_uart_read_queue();
}

void M_uart::m_uart_read_queue() {
  size_t index = 0;
  while (index < buffer_size - 1) {
    if (uart_is_readable(uart_id)) {
      char c_in = uart_getc(uart_id);

      if (c_in == '\r'){continue;} 
      if (c_in == '\n'){break;}
      buffer[index++] = c_in;
    }
  }
  buffer[index] = '\0';
  call_buffer_process(buffer);
}

void M_uart::write(const char* val){
  printf("\n%s", val);
  uart_puts(uart_id, val);
}

void M_uart::set_buffer_process(FunctionPointer fp, M_connection* instance){
  funcPtr = fp;
  connection_instance = instance;
}

void M_uart::call_buffer_process(char* buffer) {
    if (funcPtr && connection_instance) {
        (connection_instance->*funcPtr)(buffer);
    } else {
        printf("Function pointer or instance is not set!");
    }
}
