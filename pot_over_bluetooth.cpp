#include <stdio.h>

#include "pico/stdlib.h"
#include "M_callback_button.hpp"
#include "M_uart.hpp"
#include "M_connection.hpp"
#include "M_potentiometer.hpp"

#define UART_ID uart1
#define UART_TX_PIN 20
#define UART_RX_PIN 21
#define BL_STATE_PIN 2
#define PEER_MAC "F10234001AAC"

int main()
{
  stdio_init_all();

  M_callback_button A(12);
  M_callback_button B(13);
  M_callback_button X(14);
  M_callback_button Y(15);

  M_uart bt_serial(UART_ID, UART_TX_PIN, UART_RX_PIN);
  M_connection conn(BL_STATE_PIN, &bt_serial, PEER_MAC);

  M_potentiometer pot(26);

  while (true) {
    if (!conn.is_connected()){
      sleep_ms(1000);
    } else {
      int a = pot.get_pot_value();
      if (a > 0){
        char send[2] = { static_cast<char>(a + '0'), '\0' };
        bt_serial.write(send);
      }
      sleep_ms(1000);
    }
  }
}
