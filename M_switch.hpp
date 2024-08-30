#ifndef M_switch_HPP
#define M_switch_HPP

class M_switch {
public:
    M_switch(int pin_number);
    void check();
    bool on;

private:
    const int pin;
    bool button_pressed;
};

#endif
