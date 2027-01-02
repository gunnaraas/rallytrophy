// A color of four floats (r, g, b, a).
#ifndef COLOR_F_H
#define COLOR_F_H

// The color of materials, lights and the stage settings; also passed by value (RenderDevice::SetClearColor). The empty
// constructor and destructor must stay for the match.
class ColorF {
public:
    __forceinline ColorF() {}
    ColorF(float r, float g, float b, float a) { v[0] = r; v[1] = g; v[2] = b; v[3] = a; }
    ~ColorF() {}
    __forceinline void Set(float r, float g, float b, float a) { v[0] = r; v[1] = g; v[2] = b; v[3] = a; }
    union {
        float v[4];
        struct {
            float r, g, b, a;
        };
    };
};
#endif
