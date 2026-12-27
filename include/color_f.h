// A colour of four floats passed by value (RenderDevice::SetClearColor). The empty destructor makes the caller register it for unwinding.
#ifndef COLOR_F_H
#define COLOR_F_H
class ColorF {
public:
    ColorF(float red, float green, float blue, float alpha)
    {
        r = red;
        g = green;
        b = blue;
        a = alpha;
    }
    ~ColorF() {}
    float r, g, b, a;
};
#endif
