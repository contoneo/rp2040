#include <stdio.h>
#include "pico/stdlib.h"
#include "M_callback_button.hpp"
#include "M_uart.hpp"

#define UART_ID uart1
void read_queue_from_uart(char* buffer){
  printf(buffer);
}

/*
*** PANIC ***
Attempted to sleep inside of an exception handler; use busy_wait if you must
*/
void button_pressed(M_uart* uart_inst){
  uart_inst->write("AT+RST");
}

int main()
{
  stdio_init_all();

  M_uart bt_serial(uart1, read_queue_from_uart);
  M_callback_button at_per_uart(15, &bt_serial, button_pressed);

  while (true) {
    sleep_ms(1000);
  }
}
