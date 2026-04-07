#ifndef LED_INTERFACE_H
#define LED_INTERFACE_H

class ILed {
public:
    virtual ~ILed() = default;
    virtual void init() = 0;
    virtual void turnOn() = 0;
    virtual void turnOff() = 0;
    virtual void toggle() = 0;
};

#endif // LED_INTERFACE_H