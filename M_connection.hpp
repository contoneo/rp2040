#ifndef M_CONNECTION_HPP
#define M_CONNECTION_HPP

#include <cstdint>

#include "pico/types.h"
#include "pico/time.h"

class M_uart;

// Sequences the JDY-08 pairing handshake: what to send, in what order, and how
// long to wait. The wire format itself — command strings, reply matching,
// +DEV: parsing — lives in jdy08.hpp.
//
// poll() must be called regularly from the main loop; it is where every line
// is parsed and every AT command is sent. The GPIO interrupt only records
// events into volatile flags. Retries are driven by explicit timeouts, not by
// the module's STATE-pin blinking.
class M_connection {
public:
  M_connection(uint, M_uart*, const char* mac);

  void poll();
  void start_connection();   // force the handshake back to the beginning
  bool is_connected();

private:
  enum class State {
    Idle,          // waiting out the retry backoff, nothing outstanding
    ResetSent,     // AT+RST sent, waiting for +OK
    ResetWait,     // +OK seen; module is rebooting and ignores commands
    ScanSent,      // AT+SCAN1 sent, waiting for +OK
    Scanning,      // consuming +DEV: lines until +SCAN:STOP
    ConnectSent,   // AT+CONNETn sent, waiting for +OK
    Connected,
  };

  // Time spent in Idle before starting a handshake. Doubles as the link probe:
  // long enough to catch a STATE blink, which is what proves we are NOT linked.
  static constexpr uint32_t IDLE_DWELL_MS = 1500;
  static constexpr uint32_t RESET_TIMEOUT_MS = 3000;
  static constexpr uint32_t RESET_SETTLE_MS = 2000;   // fallback if STATE never pulses
  static constexpr uint32_t SCAN_OK_TIMEOUT_MS = 5000;
  static constexpr uint32_t SCAN_RESULTS_TIMEOUT_MS = 10000;
  static constexpr uint32_t CONNECT_TIMEOUT_MS = 10000;

  M_uart* uart_serial;
  const uint connection_pin;
  const char* mac_to_connect;

  State state;
  absolute_time_t deadline;
  int8_t peer_slot;          // AT+CONNET slot of the peer in the *current* scan; -1 = not seen
  bool edge_during_dwell;    // STATE pulsed while Idle => still searching, not linked

  // STATE pin pulsed low: set by the ISR, latched and cleared by poll(). What it
  // means depends on the state — link lost when Connected, module ready in
  // ResetWait, still searching in Idle.
  volatile bool state_fell;

  static M_connection* instance;
  static void trampoline_callback(uint gpio, uint32_t events);
  void gpio_callback(uint gpio, uint32_t events);

  void send_and_arm(const char* cmd, State next, uint32_t timeout_ms);
  void on_line(const char* line);
};

#endif
