#ifndef M_CONNECTION_HPP
#define M_CONNECTION_HPP

class M_connection {
public:
  M_connection();

  int cmd;
  const char* get_cmd();
  bool buffer_process(char* buffer);

private:
  static M_connection* instance;
  const char* commands[3];
  char* addresses[8];
  int address_idx;
  int get_address_idx();
  void free_addresses_memory();

  int check_step;
  typedef bool (*CheckBufferPtr)(char*);
  CheckBufferPtr check_buffer_fcn_array[3];

  static bool check_ok(char* buffer);
  static bool get_addr_from_bff(char* buffer);
  static bool check_scan_stop(char* buffer);

  bool is_current_step_ok;
  const char* mac_to_connect;

  const char* concatenate(const char* str, int num);
};

#endif
