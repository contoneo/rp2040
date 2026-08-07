#include "hardware/gpio.h"
#include <stdio.h>
#include <cstring>

#include "M_uart.hpp"
#include "M_connection.hpp"

M_connection::M_connection(uint pin_number, M_uart* uart_inst, const char* mac) :
  connection_pin(pin_number), uart_serial(uart_inst), connection_status(false),
  check_step(0), cmd(0), commands{ "AT+RST", "AT+SCAN1"}, mac_to_connect(mac)
{
  instance = this;

  gpio_init(connection_pin);
  gpio_set_dir(connection_pin, GPIO_IN);
  gpio_set_irq_enabled_with_callback(connection_pin, GPIO_IRQ_EDGE_FALL, true, trampoline_callback);
  /* the previous function replaces the following three:
  gpio_set_irq_enabled(connection_pin, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);
  gpio_set_irq_callback(trampoline_callback);
  irq_set_enabled(IO_IRQ_BANK0, true);
  */
  connet_cmd[0] = '\0';
  connet_cmd_set = false;
  uart_serial->set_buffer_process(&M_connection::buffer_process, this);
}

bool M_connection::start_connection(){
  if (gpio_get(connection_pin)){
    connection_status = true;
    return true;
  }
  cmd = 0;
  check_step = 0;
  connet_cmd_set = false;

  uart_serial->write((char*)commands[cmd]);
  return false;
}

bool M_connection::is_connected(){
  return (gpio_get(connection_pin) && connection_status);
}

M_connection* M_connection::instance = nullptr;

void M_connection::trampoline_callback(uint gpio, uint32_t events) {
  instance->gpio_callback(gpio, events);
}

void M_connection::gpio_callback(uint gpio, uint32_t events) {
  if (gpio == connection_pin && (events & GPIO_IRQ_EDGE_FALL)) {
    printf("\n|BL -> 0|");
    if (cmd == 0 || cmd == 1){
      uart_serial->write(commands[cmd]);
    } 
  } else  if (gpio == 12 && (events & GPIO_IRQ_EDGE_FALL)) {
    cmd = 5;
    uart_serial->write("AT+CONNET1");
  } else  if (gpio == 13 && (events & GPIO_IRQ_EDGE_FALL)) {
    cmd = 5;
    if (connet_cmd_set){
      uart_serial->write(connet_cmd);
    }
  } else  if (gpio == 14 && (events & GPIO_IRQ_EDGE_FALL)) {
    cmd = 5;
    uart_serial->write("AT+CONNET0");
  } else  if (gpio == 15 && (events & GPIO_IRQ_EDGE_FALL)) {
    start_connection();
  }
}

/* pattern at handshake when connecting with the other jdy-08 or jdy-23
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
    } else if (connet_cmd_set){
      uart_serial->write(connet_cmd);
      cmd++;
    }
  } else if (cmd == 2) {
    if (check_ok(buffer)){
      while (!gpio_get(connection_pin));
      connection_status = true;
    } else {
      start_connection();
    }
  }
}

bool M_connection::check_ok(char* buffer){
  return (strcmp(buffer, "+OK") == 0);
}

bool M_connection::get_connet_cmd(char* buffer){
  // buffer: "+DEV:1=F10234001AAC,-75,TX_2"
  int id;
  char mac[13] = {0};

  sscanf(buffer, "+DEV:%d", &id);
  char* equalPos = strchr(buffer, '=');
  strncpy(mac, equalPos + 1, 12);

  if (strcmp(mac, mac_to_connect) == 0) {
    strcpy(connet_cmd, "AT+CONNET");
    id--;
    connet_cmd[9] = (char)(id + '0');
    connet_cmd[10] = '\0';
    connet_cmd_set = true;
    return true;
  } else{
    return false;
  }
}

bool M_connection::check_scan_stop(char* buffer){
  return (strcmp(buffer, "+SCAN:STOP") == 0);
}
