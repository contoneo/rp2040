#include <stdio.h>
#include <cstring>
#include <stdlib.h>
#include "M_connection.hpp"

/*
AT+RST<+ERR>
AT+RST<+OK>
  AT+SCAN1<+OK><+SCAN:STOP>
  AT+SCAN1<+OK><+DEV:1=F10234001AAC,-75,TX_2><+DEV:2=7777190E0355,-50,JDY-23><+SCAN:STOP>
*/

M_connection::M_connection() : 
  check_step(0), cmd(0), commands{ "AT+RST", "AT+SCAN1"}, mac_to_connect("F10234001AAC"), counter(0)
{
  connet_cmd = nullptr;
}

bool M_connection::buffer_process(char* buffer){
  printf("<%s>", buffer);
  if (cmd == 0){
    if (check_ok(buffer)){
      cmd++;
      return true;
    }
  } else if (cmd == 1 && check_step == 0){
    if (check_ok(buffer)){
      check_step++;
      return true;
    }
  } else if (cmd == 1 && check_step > 0){
    if (!check_scan_stop(buffer)){
      if (get_connet_cmd(buffer)){
        printf("connet_cmd: %s", connet_cmd);
        return true;
      }
    } else {
      printf("***");
    }
  }

  return false;
}

const char* M_connection::get_cmd(){
  printf("%d", counter++);
  if (cmd < 2){
    return commands[cmd];
  } else {
    return NULL;
  }
}

bool M_connection::check_ok(char* buffer){
  return (strcmp(buffer, "+OK") == 0);
}

bool M_connection::get_connet_cmd(char* buffer){
  // buffer: "+DEV:1=F10234001AAC,-75,TX_2"
  char *id = new char();
  char mac[13] = {0};

  sscanf(buffer, "+DEV:%c", id);
  char* equalPos = strchr(buffer, '=');
  strncpy(mac, equalPos + 1, 12);

  if (strcmp(mac, mac_to_connect) == 0) {
    connet_cmd = new char[11];
    strcpy(connet_cmd, "AT+CONNET");
    connet_cmd[9] = *id;
    connet_cmd[10] = '\0';
    return true;
  } else{
    return false;
  }
}

bool M_connection::check_scan_stop(char* buffer){
  return (strcmp(buffer, "+SCAN:STOP") == 0);
}