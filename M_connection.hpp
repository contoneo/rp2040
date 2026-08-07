#ifndef M_CONNECTION_HPP
#define M_CONNECTION_HPP

class M_uart;

class M_connection {
public:
  M_connection(uint, M_uart*, const char* mac);
  bool start_connection();
  bool is_connected();

private:
  M_uart* uart_serial;
  const uint connection_pin;
  bool connection_status;

  static M_connection* instance;
  static void trampoline_callback(uint gpio, uint32_t events);
  void gpio_callback(uint gpio, uint32_t events);

  const char* mac_to_connect;
  int check_step;
  int cmd;
  const char* commands[2];
  char connet_cmd[11];
  bool connet_cmd_set;

  void buffer_process(char* buffer);
  bool check_ok(char* buffer);
  bool get_connet_cmd(char* buffer);
  bool check_scan_stop(char* buffer);
};

#endif
