#ifndef M_CONNECTION_HPP
#define M_CONNECTION_HPP

class M_connection {
public:
  M_connection();

  int step;
  const char* next_step();
  void buffer_process(char* buffer);

private:
  const char* commands[3];
  char* addresses[8];
  void get_addr_from_bff(char* buffer);
};

#endif
