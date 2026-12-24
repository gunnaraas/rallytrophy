// A colour of four floats passed by value (RenderDevice::SetClearColor). The empty destructor makes the caller register it for unwinding.
// 2026-12-24 (iteration 341): one class for RectArg (include/unk_481390.h) and ShadowColor (include/unk_46fdf0.h). Previous lines: commit 14e29c31.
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
