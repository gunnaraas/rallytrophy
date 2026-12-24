/* The renderer's typed-character queue (slot 8 reads one character, slot 9 empties it) as the screens with a name field use it.
 * 2026-12-24 (iteration 340): one class for C_Device (src/unk_44ea60.cpp) and A4_Device (src/unk_43d770.cpp). */
#ifndef TEXT_DEVICE_H
#define TEXT_DEVICE_H

class TextInputDevice : public RenderDevice {
public:
    void SetTextInput(int on) { textInput = on; }
    int textInput;                     // 0x2c: characters are queued
    BYTE unk30[0x5c - 0x30];
    int pending;                       // 0x5c: typed characters waiting
};

#endif
