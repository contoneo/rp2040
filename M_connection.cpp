#include "hardware/gpio.h"
#include <stdio.h>
#include <cstring>

#include "M_uart.hpp"
#include "M_connection.hpp"

M_connection::M_connection(uint pin_number, M_uart* uart_inst, const char* mac) :
  uart_serial(uart_inst), connection_pin(pin_number), mac_to_connect(mac),
  commands{ "AT+RST", "AT+SCAN1"},
  state(State::Idle), connet_cmd_set(false), edge_during_dwell(false),
  state_fell(false)
{
  instance = this;
  connet_cmd[0] = '\0';
  // Dwell in Idle first so poll() can tell "already linked" (STATE steady high)
  // from "searching" (STATE blinking) before deciding to handshake.
  deadline = make_timeout_time_ms(IDLE_DWELL_MS);

  // gpio_init() already leaves the pin an input
  gpio_init(connection_pin);
  gpio_set_irq_enabled_with_callback(connection_pin, GPIO_IRQ_EDGE_FALL, true, trampoline_callback);
}

M_connection* M_connection::instance = nullptr;

void M_connection::trampoline_callback(uint gpio, uint32_t events) {
  instance->gpio_callback(gpio, events);
}

// ISR context. Record the event and return; poll() does the work.
void M_connection::gpio_callback(uint gpio, uint32_t events) {
  if (gpio == connection_pin && (events & GPIO_IRQ_EDGE_FALL)) {
    state_fell = true;
  }
}

void M_connection::start_connection() {
  connet_cmd_set = false;
  edge_during_dwell = false;
  state = State::Idle;
  deadline = make_timeout_time_ms(IDLE_DWELL_MS);
}

bool M_connection::is_connected() {
  return (state == State::Connected && gpio_get(connection_pin));
}

void M_connection::send_and_arm(const char* cmd, State next, uint32_t timeout_ms) {
  uart_serial->write(cmd);
  state = next;
  deadline = make_timeout_time_ms(timeout_ms);
}

/* pattern at handshake when connecting with the other jdy-08 or jdy-23
AT+RST<+ERR>
AT+RST<+OK>
  AT+SCAN1<+OK><+SCAN:STOP>
  AT+SCAN1<+OK><+DEV:1=F10234001AAC,-75,TX_2><+DEV:2=7777190E0355,-50,JDY-23><+SCAN:STOP>
*/
void M_connection::poll() {
  const bool edge_this_poll = state_fell;   // module pulsed STATE low since last poll
  state_fell = false;

  if (edge_this_poll && state == State::Connected) {
    printf("\n|link lost|");
    start_connection();
  }

  char line[M_uart::LINE_MAX];
  while (uart_serial->pop_line(line, sizeof line)) {
    printf("<%s>", line);
    on_line(line);
  }

  switch (state) {
    case State::Idle:
      if (edge_this_poll) { edge_during_dwell = true; }
      if (time_reached(deadline)) {
        // A STATE pin that has stayed high for the whole dwell means the module
        // is already linked — it auto-reconnects to its last peer on power-up.
        // In that state it is in transparent data mode and will not answer AT
        // commands at all, so handshaking would just spam "AT+RST" at the peer.
        if (gpio_get(connection_pin) && !edge_during_dwell) {
          printf("\n|already linked|");
          state = State::Connected;
        } else {
          send_and_arm(commands[0], State::ResetSent, RESET_TIMEOUT_MS);
        }
      }
      break;

    case State::ResetWait:
      // A STATE pulse means the module finished rebooting and is listening
      // again — that is the reliable cue. The timer is only a fallback so a
      // module that never pulses still makes progress.
      if (edge_this_poll || time_reached(deadline)) {
        send_and_arm(commands[1], State::ScanSent, SCAN_OK_TIMEOUT_MS);
      }
      break;

    case State::Connected:
      break;

    default:
      if (time_reached(deadline)) {
        printf("\n|timeout|");
        start_connection();
      }
      break;
  }
}

void M_connection::on_line(const char* line) {
  switch (state) {
    case State::ResetSent:
      // Anything other than +OK (e.g. +ERR) is ignored; the timeout retries.
      // The module acknowledges AT+RST and *then* reboots, discarding anything
      // sent during that window — so don't scan yet, wait for it to come back.
      if (check_ok(line)) {
        state = State::ResetWait;
        deadline = make_timeout_time_ms(RESET_SETTLE_MS);
      }
      break;

    case State::ScanSent:
      if (check_ok(line)) {
        connet_cmd_set = false;
        state = State::Scanning;
        deadline = make_timeout_time_ms(SCAN_RESULTS_TIMEOUT_MS);
      }
      break;

    case State::Scanning:
      if (!check_scan_stop(line)) {
        if (get_connet_cmd(line)) {
          printf("\nconnet_cmd: %s", connet_cmd);
        }
      } else if (connet_cmd_set) {
        send_and_arm(connet_cmd, State::ConnectSent, CONNECT_TIMEOUT_MS);
      } else {
        send_and_arm(commands[1], State::ScanSent, SCAN_OK_TIMEOUT_MS);  // peer absent, scan again
      }
      break;

    case State::ConnectSent:
      if (check_ok(line)) {
        printf("\n|connected|");
        state = State::Connected;
      }
      break;

    default:
      break;
  }
}

bool M_connection::check_ok(const char* line){
  return (strcmp(line, "+OK") == 0);
}

bool M_connection::check_scan_stop(const char* line){
  return (strcmp(line, "+SCAN:STOP") == 0);
}

bool M_connection::get_connet_cmd(const char* line){
  // line: "+DEV:1=F10234001AAC,-75,TX_2"
  int id;
  char mac[13] = {0};

  if (strncmp(line, "+DEV:", 5) != 0) { return false; }
  if (sscanf(line, "+DEV:%d", &id) != 1) { return false; }
  if (id < 1 || id > 10) { return false; }   // AT+CONNETn takes a single digit

  const char* equalPos = strchr(line, '=');
  if (equalPos == nullptr || strlen(equalPos + 1) < 12) { return false; }
  strncpy(mac, equalPos + 1, 12);

  if (strcmp(mac, mac_to_connect) != 0) { return false; }

  strcpy(connet_cmd, "AT+CONNET");
  connet_cmd[9] = (char)((id - 1) + '0');
  connet_cmd[10] = '\0';
  connet_cmd_set = true;
  return true;
}
