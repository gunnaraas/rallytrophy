// A color of four floats passed by value (RenderDevice::SetClearColor). The empty destructor must stay for the match.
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
