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
  check_step(0), cmd(0), commands{ "AT+RST", "AT+SCAN1", "AT+CONNET"}, is_current_step_ok(false), mac_to_connect("F10234001AAC"),
  address_idx(8)
  {
    instance = this;

    check_buffer_fcn_array[0] = check_ok;
    check_buffer_fcn_array[1] = get_addr_from_bff;
    check_buffer_fcn_array[2] = check_scan_stop;

    for (int i = 0; i < 8; i++) {
        addresses[i] = nullptr;
    }
}

M_connection* M_connection::instance = nullptr;

bool M_connection::buffer_process(char* buffer){
  printf("<%s>", buffer);
  if (cmd == 0){
    if (check_buffer_fcn_array[0](buffer)){
      cmd++;
      return true;
    }
  } else if (cmd == 1 && check_step == 0){
    if (check_buffer_fcn_array[0](buffer)){
      check_step++;
      return true;
    }
  } else if (cmd == 1 && check_step > 0){
    if (!check_buffer_fcn_array[2](buffer)){
      check_buffer_fcn_array[1](buffer);
    } else {
      address_idx = get_address_idx();
      free_addresses_memory();
      if (address_idx < 8){
        printf("The mac is at %d", address_idx);
        return true;
      }
    }
  }

  return false;
}

const char* M_connection::get_cmd(){
  if (cmd < 2){
    return commands[cmd];
  } else if (cmd == 3){
    return concatenate(commands[cmd], address_idx);
  } else {
    return NULL;
  }
}

const char* M_connection::concatenate(const char* str, int num) {
    // Convert the integer to a string
    char num_str[11]; // Large enough to hold any 32-bit integer (-2147483648 to 2147483647)
    sprintf(num_str, "%d", num);

    // Allocate enough space for the final string
    size_t result_len = strlen(str) + strlen(num_str) + 1; // +1 for null terminator
    char* result = (char*)malloc(result_len);

    // Concatenate the strings
    strcpy(result, str);
    strcat(result, num_str);

    return (const char*)result; // Cast to const char* to prevent modification
}

bool M_connection::check_ok(char* buffer){
  return (strcmp(buffer, "+OK") == 0);
}

bool M_connection::get_addr_from_bff(char* buffer){
  // buffer: "+DEV:1=F10234001AAC,-75,TX_2"
  int id = 0;
  char mac[13] = {0};

  sscanf(buffer, "+DEV:%d", &id);
  const char* equalPos = strchr(buffer, '=');
  strncpy(mac, equalPos + 1, 12);

  if (id > 0){
    instance->addresses[id-1] = new char[18];
    strcpy(instance->addresses[id-1], mac);
    return true;
  } else{
    return false;
  }
}

bool M_connection::check_scan_stop(char* buffer){
  return strcmp(buffer, "+SCAN:STOP") == 0;
}

int M_connection::get_address_idx(){
  for (int i=0; i<8; i++){
    if (addresses[i] != nullptr) {
      if (strcmp(mac_to_connect, addresses[i]) == 0) {
        return i;
      }
    }
  }
  return 8;
}

void M_connection::free_addresses_memory(){
  for (int i=0; i<8; i++){
    if (addresses[i] != nullptr) {
      delete[] addresses[i];
      addresses[i] = nullptr;
    }
  }
}
/*
bool M_connection::get_addr_from_bff(char* buffer){
  // buffer: "+DEV:1=F10234001AAC,-75,TX_2"
  const char* delimiters = ":=,";
  strtok(buffer, delimiters);
  int id = atoi(strtok(nullptr, delimiters));
  char* mac = strtok(nullptr, delimiters);
  if (id > 0 && strlen(mac)==13){
    addresses[id-1] = mac;
    return true;
  }
  return false;
}
*/