#ifndef M_CONNECTION_HPP
#define M_CONNECTION_HPP

#include "pico/types.h"
#include "pico/time.h"

class M_uart;

class M_connection {
public:
  typedef void (*PayloadHandler)(const char*);

  // mac is the target device's address, e.g. "F10234001AAC". It is copied, so
  // the caller's string does not have to outlive this object.
  M_connection(uint, M_uart*, const char* mac);
  bool start_connection();
  bool is_connected();

  // Must be called from the main loop. Every interrupt event and every received
  // line is acted on here, never in interrupt context.
  void poll();
  // Receives data sent by the slave once the link is up.
  void set_payload_handler(PayloadHandler);

private:
  // While handshaking, incoming lines are AT replies and drive the state machine.
  // Once transparent, they are data from the slave and must never reach it.
  enum Mode { MODE_HANDSHAKE, MODE_TRANSPARENT };
  static const uint32_t CONNECT_TIMEOUT_MS = 5000;

  M_uart* uart_serial;
  const uint connection_pin;
  bool connection_status;
  Mode mode;

  static M_connection* instance;
  static void trampoline_callback(uint gpio, uint32_t events);
  void gpio_callback(uint gpio, uint32_t events);

  // Written in interrupt context, consumed by poll().
  volatile bool pending_state_edge;
  volatile uint pending_button;

  bool waiting_for_state;
  absolute_time_t state_deadline;

  char mac_to_connect[13];
  int check_step;
  int cmd;
  const char* commands[2];
  // "AT+CONNET" + index + terminator. Fixed storage: no allocation on the
  // connection path. Only meaningful while connet_cmd_valid is true.
  char connet_cmd[11];
  bool connet_cmd_valid;
  PayloadHandler payload_handler;

  void service_gpio_events();
  void service_state_pin();
  void buffer_process(char* buffer);
  void payload_process(const char* payload);
  bool check_ok(char* buffer);
  bool get_connet_cmd(char* buffer);
  bool check_scan_stop(char* buffer);
};

#endif
