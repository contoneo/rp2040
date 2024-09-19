#ifndef M_CONNECTION_HPP
#define M_CONNECTION_HPP

class M_connection {
public:
  M_connection();

  int cmd;
  const char* get_cmd();
  bool buffer_process(char* buffer);

private:
  const char* mac_to_connect;
  const char* commands[2];
  char* connet_cmd;
  int check_step;

  bool check_ok(char* buffer);
  bool get_connet_cmd(char* buffer);
  bool check_scan_stop(char* buffer);

  int counter;
};

#endif
