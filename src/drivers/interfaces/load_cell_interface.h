#ifndef LOAD_CELL_INTERFACE_H
#define LOAD_CELL_INTERFACE_H

class ILoadCell {
public:
    virtual ~ILoadCell() = default;
    virtual void init() = 0;
    virtual void tare() = 0;
    virtual float getWeight() = 0;
};

#endif // LOAD_CELL_INTERFACE_H