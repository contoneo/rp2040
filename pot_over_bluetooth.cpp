#include <stdio.h>

#include "pico/stdlib.h"
#include "pico/time.h"
#include "M_callback_button.hpp"
#include "M_uart.hpp"
#include "M_connection.hpp"
#include "M_potentiometer.hpp"

#define UART_ID uart1
#define BT_TX_PIN 20
#define BT_RX_PIN 21
#define BT_STATE_PIN 2
#define BT_TARGET_MAC "F10234001AAC"
#define POT_INTERVAL_MS 1000

static void on_payload(const char* payload)
{
  printf("\n[slave] %s", payload);
}

int main()
{
  stdio_init_all();

  M_callback_button A(12);
  M_callback_button B(13);
  M_callback_button X(14);
  M_callback_button Y(15);

  M_uart bt_serial(UART_ID, BT_TX_PIN, BT_RX_PIN);
  M_connection conn(BT_STATE_PIN, &bt_serial, BT_TARGET_MAC);
  conn.set_payload_handler(on_payload);

  M_potentiometer pot(26);

  absolute_time_t next_sample = get_absolute_time();

  while (true) {
    conn.poll();

    if (conn.is_connected() && time_reached(next_sample)) {
      next_sample = make_timeout_time_ms(POT_INTERVAL_MS);

      int a = pot.get_pot_value();
      if (a > 0){
        char send[2] = { (char)(a + '0'), '\0' };
        bt_serial.write_line(send);
      }
    }
    sleep_ms(5);
  }
}
