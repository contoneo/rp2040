#include <stdio.h>
#include "pico/stdlib.h"
#include "M_callback_button.hpp"
#include "M_uart.hpp"
#include "M_bl.hpp"

#define UART_ID uart1
void read_queue_from_uart(char* buffer){
  printf(buffer);
}

int main()
{
  stdio_init_all();

  M_callback_button A(12);
  M_callback_button B(13);
  M_callback_button X(14);
  M_callback_button Y(15);
  M_uart bt_serial(uart1, read_queue_from_uart);
  M_bl bluetooth_module(2, &bt_serial);

  while (true) {
    sleep_ms(1000);
  }
}
