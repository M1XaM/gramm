#ifndef MIC_INTERFACE_H
#define MIC_INTERFACE_H

// Basic microphone interface
class IMic {
public:
    virtual ~IMic() = default;
    virtual void init() = 0;
    virtual int readSample() = 0;
    virtual size_t readChunk(char* buffer, size_t size) = 0;
};

#endif // MIC_INTERFACE_H