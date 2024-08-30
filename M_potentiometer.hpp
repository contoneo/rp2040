#ifndef M_POTENTIOMETER_HPP
#define M_POTENTIOMETER_HPP

class M_potentiometer {
public:
  M_potentiometer(int pin);  // Constructor
  // ~M_potentiometer(); // Destructor

  int get_pot_value();
private:
  int potValue;
  uint8_t set_pot;
  int repetitions;
  const int req_repetitions;
};

#endif
