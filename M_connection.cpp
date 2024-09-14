#include <stdio.h>
#include "M_connection.hpp"

M_connection::M_connection() : step(0), commands{ "AT+RST", "AT+SCAN1", "AT+CONNET0"}{
}

void M_connection::buffer_process(char* buffer){
  printf("<%s>", buffer);
  if (step == 1) {
    get_addr_from_bff(buffer);
  }
}

void M_connection::get_addr_from_bff(char* buffer){

}

const char* M_connection::next_step(){
  if (step <1){
    return commands[++step];
  } else {
    return NULL;
  }
}