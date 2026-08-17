#include <stdio.h>

#include "pico/stdlib.h"
#include "M_uart.hpp"
#include "M_connection.hpp"
#include "M_potentiometer.hpp"

// The Seeed XIAO RP2040 exposes only 11 GPIOs (D0-D10), and GP20/21 aren't
// among them. RP2040's UART-to-GPIO mux is fixed in silicon, and of the two
// UART1 TX/RX pairs that land on exposed pins, only the TX half (GP4) is
// actually broken out — so UART0 on GP0/GP1 (D6/D7) is the only full-duplex
// hardware UART the XIAO can offer this link.
#if defined(SEEED_XIAO_RP2040)
  #define UART_ID uart0
  #define UART_TX_PIN 0   // D6
  #define UART_RX_PIN 1   // D7
#else
  #define UART_ID uart1
  #define UART_TX_PIN 20
  #define UART_RX_PIN 21
#endif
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
#ifndef SEEED_XIAO_RP2040
  uint32_t last_dropped = 0;
#endif
  bool was_connected = false;

  while (true) {
    conn.poll();   // parses RX lines and drives the handshake, in main context

    const bool linked = conn.is_connected();
    if (linked && !was_connected) { pot.force_resend(); }
    was_connected = linked;

    if (time_reached(next_tick)) {
      next_tick = delayed_by_ms(next_tick, SAMPLE_MS);

#ifndef SEEED_XIAO_RP2040
      uint32_t dropped = bt_serial.dropped_lines();
      if (dropped != last_dropped) {
        printf("\n|rx lines dropped: %lu|", (unsigned long)dropped);
        last_dropped = dropped;
      }
#endif

      int a = pot.get_pot_value();
      if (a > 0 && linked){
        char send[2] = { static_cast<char>(a + '0'), '\0' };
        bt_serial.write(send);
      }
    }

    sleep_ms(POLL_MS);
  }
}
