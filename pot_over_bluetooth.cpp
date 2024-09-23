#include <stdio.h>

#include "pico/stdlib.h"
#include "M_callback_button.hpp"
#include "M_uart.hpp"
#include "M_connection.hpp"
#include "M_potentiometer.hpp"

#define UART_ID uart1

int main()
{
  stdio_init_all();

  M_callback_button A(12);
  M_callback_button B(13);
  M_callback_button X(14);
  M_callback_button Y(15);

  M_uart bt_serial(uart1);
  M_connection conn(2, &bt_serial);

  M_potentiometer pot(26);

  while (true) {
    if (!conn.is_connected()){
      sleep_ms(1000);
    } else {
      int a = pot.get_pot_value();
      if (a > 0){
        char* send = new char[2];
        send[0] = (char)(a + '0'); 
        send[1] = '\0';
        bt_serial.write(send);
      }
      sleep_ms(1000);
    }
  }
}
