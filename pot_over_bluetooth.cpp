#include <stdio.h>

#include "pico/stdlib.h"
#include "M_uart.hpp"
#include "M_connection.hpp"
#include "M_potentiometer.hpp"

#define UART_ID uart1
#define UART_TX_PIN 20
#define UART_RX_PIN 21
#define BL_STATE_PIN 2
#define POT_PIN 26     // must be GP26..29; the ADC channel is derived from it
#define PEER_MAC "F10234001AAC"

#define POLL_MS 10     // how often conn.poll() drains the RX queue
#define SAMPLE_MS 50   // potentiometer sampling cadence

int main()
{
  stdio_init_all();

  M_uart bt_serial(UART_ID, UART_TX_PIN, UART_RX_PIN);
  M_connection conn(BL_STATE_PIN, &bt_serial, PEER_MAC);

  M_potentiometer pot(POT_PIN);

  absolute_time_t next_tick = get_absolute_time();
  uint32_t last_dropped = 0;
  bool was_connected = false;

  while (true) {
    conn.poll();   // parses RX lines and drives the handshake, in main context

    const bool linked = conn.is_connected();
    if (linked && !was_connected) { pot.force_resend(); }
    was_connected = linked;

    if (time_reached(next_tick)) {
      next_tick = delayed_by_ms(next_tick, SAMPLE_MS);

      uint32_t dropped = bt_serial.dropped_lines();
      if (dropped != last_dropped) {
        printf("\n|rx lines dropped: %lu|", (unsigned long)dropped);
        last_dropped = dropped;
      }

      int a = pot.get_pot_value();
      if (a > 0 && linked){
        char send[2] = { static_cast<char>(a + '0'), '\0' };
        bt_serial.write(send);
      }
    }

    sleep_ms(POLL_MS);
  }
}
