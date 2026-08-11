#ifndef JDY08_HPP
#define JDY08_HPP

#include <cstddef>

// Wire vocabulary of the JDY-08 BLE module in AT (master) mode.
//
// Pure functions over single response lines: no state, no I/O, no side effects.
// Everything about *when* to send what — sequencing, timeouts, retries — lives
// in M_connection instead.
namespace jdy08 {

  inline constexpr const char* RESET = "AT+RST";
  inline constexpr const char* SCAN  = "AT+SCAN1";

  inline constexpr size_t MAC_LEN          = 12;
  inline constexpr size_t CONNECT_CMD_SIZE = 11;   // "AT+CONNETn" + NUL
  inline constexpr int    MAX_SLOT         = 9;    // AT+CONNETn takes one digit

  bool is_ok(const char* line);
  bool is_error(const char* line);
  bool is_scan_stop(const char* line);

  // "+DEV:1=F10234001AAC,-75,TX_2" -> index = 1, mac = "F10234001AAC".
  // Returns false, leaving the outputs untouched, if the line is not a
  // well-formed +DEV: record or the index cannot fit AT+CONNETn.
  bool parse_dev(const char* line, int& index, char (&mac)[MAC_LEN + 1]);

  // Writes "AT+CONNET<slot>" for a zero-based slot. False if out of range.
  bool make_connect_cmd(int slot, char (&out)[CONNECT_CMD_SIZE]);
}

#endif
