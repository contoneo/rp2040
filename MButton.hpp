#ifndef MBUTTON_HPP
#define MBUTTON_HPP

class MButton {
public:
    MButton(int pin_number);
    void check();
    bool on;

private:
    const int pin;
    bool button_pressed;
};

#endif
