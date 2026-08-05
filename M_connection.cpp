#include "hardware/gpio.h"
#include "hardware/irq.h"
#include "hardware/sync.h"
#include "pico/time.h"
#include <stdio.h>
#include <cstring>

#include "M_uart.hpp"
#include "M_connection.hpp"

M_connection::M_connection(uint pin_number, M_uart* uart_inst, const char* mac) :
  uart_serial(uart_inst), connection_pin(pin_number), connection_status(false),
  mode(MODE_HANDSHAKE), pending_state_edge(false), pending_button(0),
  waiting_for_state(false), mac_to_connect{},
  check_step(0), cmd(0), commands{ "AT+RST", "AT+SCAN1"},
  connet_cmd{}, connet_cmd_valid(false), payload_handler(nullptr)
{
  instance = this;

  strncpy(mac_to_connect, mac, sizeof(mac_to_connect) - 1);

  gpio_init(connection_pin);
  gpio_set_dir(connection_pin, GPIO_IN);

  gpio_set_irq_enabled_with_callback(connection_pin, GPIO_IRQ_EDGE_FALL, true, trampoline_callback);
  // One callback serves the whole bank, so this class owns the bank's priority.
  // The buttons must not set it from their own pin numbers.
  irq_set_priority(IO_IRQ_BANK0, PICO_HIGHEST_IRQ_PRIORITY);
}

void M_connection::set_payload_handler(PayloadHandler handler){
  payload_handler = handler;
}

bool M_connection::start_connection(){
  waiting_for_state = false;

  if (gpio_get(connection_pin)){
    connection_status = true;
    mode = MODE_TRANSPARENT;
    return true;
  }
  cmd = 0;
  check_step = 0;
  mode = MODE_HANDSHAKE;
  connection_status = false;
  connet_cmd_valid = false;

  uart_serial->write(commands[cmd]);
  return false;
}

bool M_connection::is_connected(){
  return (gpio_get(connection_pin) && connection_status);
}

M_connection* M_connection::instance = nullptr;

void M_connection::trampoline_callback(uint gpio, uint32_t events) {
  instance->gpio_callback(gpio, events);
}

// Interrupt context: record which edge arrived and get out. No UART writes, no
// printf, no waiting.
void M_connection::gpio_callback(uint gpio, uint32_t events) {
  if (!(events & GPIO_IRQ_EDGE_FALL)){return;}

  if (gpio == connection_pin) {
    pending_state_edge = true;
  } else {
    pending_button = gpio;
  }
}

void M_connection::poll(){
  service_gpio_events();

  char line[M_uart::LINE_MAX];
  while (uart_serial->read_line(line, sizeof(line))) {
    if (mode == MODE_TRANSPARENT){
      payload_process(line);
    } else {
      buffer_process(line);
    }
  }

  service_state_pin();
}

void M_connection::service_gpio_events(){
  uint32_t save = save_and_disable_interrupts();
  bool state_edge = pending_state_edge;
  uint button = pending_button;
  pending_state_edge = false;
  pending_button = 0;
  restore_interrupts(save);

  if (state_edge) {
    printf("\n|BL -> 0|");
    if (mode == MODE_HANDSHAKE && (cmd == 0 || cmd == 1)){
      uart_serial->write(commands[cmd]);
    }
  }

  if (button == 12) {
    cmd = 5;
    uart_serial->write("AT+CONNET1");
  } else if (button == 13) {
    if (connet_cmd_valid) {
      cmd = 5;
      uart_serial->write(connet_cmd);
    }
  } else if (button == 14) {
    cmd = 5;
    uart_serial->write("AT+CONNET0");
  } else if (button == 15) {
    start_connection();
  }
}

// Replaces the busy-wait that used to run inside the UART interrupt: the STATE
// pin is sampled once per poll, with a deadline so a module that never asserts
// it cannot hang the firmware.
void M_connection::service_state_pin(){
  bool pin_high = gpio_get(connection_pin);

  if (waiting_for_state) {
    if (pin_high) {
      waiting_for_state = false;
      connection_status = true;
      mode = MODE_TRANSPARENT;
      printf("\n|connected|");
    } else if (time_reached(state_deadline)) {
      waiting_for_state = false;
      printf("\n|connect timeout|");
      start_connection();
    }
  } else if (mode == MODE_TRANSPARENT && !pin_high) {
    printf("\n|disconnected|");
    connection_status = false;
    mode = MODE_HANDSHAKE;
    cmd = 0;
    check_step = 0;
  }
}

/*
AT+RST<+ERR>
AT+RST<+OK>
  AT+SCAN1<+OK><+SCAN:STOP>
  AT+SCAN1<+OK><+DEV:1=F10234001AAC,-75,TX_2><+DEV:2=7777190E0355,-50,JDY-23><+SCAN:STOP>
*/
void M_connection::buffer_process(char* buffer){
  printf("<%s>", buffer);
  if (check_step == 0){
    if (check_ok(buffer)){
      if (cmd == 0){
        cmd++;
      } else if (cmd == 1){
        check_step++;
      }
    }
  } else if (cmd == 1){
    if (!check_scan_stop(buffer)){
      if (get_connet_cmd(buffer)){
        printf("connet_cmd: %s", connet_cmd);
      }
    } else if (connet_cmd_valid){
      uart_serial->write(connet_cmd);
      cmd++;
    }
  } else if (cmd == 2) {
    if (check_ok(buffer)){
      waiting_for_state = true;
      state_deadline = make_timeout_time_ms(CONNECT_TIMEOUT_MS);
    } else {
      start_connection();
    }
  }
}

// Data from the slave. It never touches the AT state machine, so a payload can
// no longer be mistaken for a failed command and trigger a reset.
void M_connection::payload_process(const char* payload){
  if (payload[0] == '\0'){return;}

  if (payload_handler != nullptr){
    payload_handler(payload);
  } else {
    printf("\n[rx] %s", payload);
  }
}

bool M_connection::check_ok(char* buffer){
  return (strcmp(buffer, "+OK") == 0);
}

bool M_connection::get_connet_cmd(char* buffer){
  // buffer: "+DEV:1=F10234001AAC,-75,TX_2"
  int id;
  char mac[13] = {0};

  if (sscanf(buffer, "+DEV:%d", &id) != 1){return false;}
  char* equalPos = strchr(buffer, '=');
  if (equalPos == nullptr){return false;}
  strncpy(mac, equalPos + 1, 12);

  if (strcmp(mac, mac_to_connect) == 0) {
    strcpy(connet_cmd, "AT+CONNET");
    id--;
    connet_cmd[9] = (char)(id + '0');
    connet_cmd[10] = '\0';
    connet_cmd_valid = true;
    return true;
  } else{
    return false;
  }
}

bool M_connection::check_scan_stop(char* buffer){
  return (strcmp(buffer, "+SCAN:STOP") == 0);
}
