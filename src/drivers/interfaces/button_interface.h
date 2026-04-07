#ifndef BUTTON_INTERFACE_H
#define BUTTON_INTERFACE_H

class IButton {
public:
    virtual ~IButton() = default;
    virtual void init() = 0;
    virtual bool isPressed() = 0;
};

#endif // BUTTON_INTERFACE_H