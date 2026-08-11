#include <cstdio>
#include <cstring>

#include "jdy08.hpp"

namespace jdy08 {

bool is_ok(const char* line) {
  return (strcmp(line, "+OK") == 0);
}

bool is_error(const char* line) {
  return (strcmp(line, "+ERR") == 0);
}

bool is_scan_stop(const char* line) {
  return (strcmp(line, "+SCAN:STOP") == 0);
}

bool parse_dev(const char* line, int& index, char (&mac)[MAC_LEN + 1]) {
  if (strncmp(line, "+DEV:", 5) != 0) { return false; }

  int id;
  if (sscanf(line, "+DEV:%d", &id) != 1) { return false; }
  if (id < 1 || id > MAX_SLOT + 1) { return false; }   // slot is id-1

  const char* eq = strchr(line, '=');
  if (eq == nullptr || strlen(eq + 1) < MAC_LEN) { return false; }

  memcpy(mac, eq + 1, MAC_LEN);
  mac[MAC_LEN] = '\0';
  index = id;
  return true;
}

bool make_connect_cmd(int slot, char (&out)[CONNECT_CMD_SIZE]) {
  if (slot < 0 || slot > MAX_SLOT) { return false; }

  strcpy(out, "AT+CONNET");
  out[9]  = (char)(slot + '0');
  out[10] = '\0';
  return true;
}

}
