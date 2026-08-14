#ifndef M_POTENTIOMETER_HPP
#define M_POTENTIOMETER_HPP

class M_potentiometer {
public:
  M_potentiometer(int pin);  // Constructor
  // ~M_potentiometer(); // Destructor

  int get_pot_value();

  // Re-prime, so the next sample is reported even if the level did not change.
  void force_resend() { set_pot = 0; }

private:
  int set_pot;  // last reported level, 1-9; 0 means "no sample yet"
};

#endif
