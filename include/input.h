// The input devices: keyboard (input.cpp), mouse (input_mouse.cpp) and game controllers (controller_input.cpp).
#ifndef INPUT_H
#define INPUT_H
#include "rallytrophy.h"

// Game controllers. Files that include controller_input.h first get the full class (0x188 bytes). Others see this
// opaque view: the full declaration breaks the match of the setup dialog in winmain.cpp.
#ifndef CONTROLLER_INPUT_H
class ControllerInput { // 0x188 bytes
public:
    ControllerInput(HWND window, int unk); // 0x495650
    ~ControllerInput();                    // 0x4959a0

private:
    char m_data[0x188];
};
#endif

// The keyboard (g_keyboardInput), a keyboard hook of the thread.
class KeyboardInput {
public:
    KeyboardInput();       // 0x4b6e10
    ~KeyboardInput();      // 0x4b6f60
    void ClearKeys(); // 0x4b7390
};

// The mouse (g_mouseInput): a thread mouse hook, shared and counted by all instances, that keeps the cursor position
// (static, 0x57ba00) and the button edges.
// History: analysis/history/headers.md
class MouseInput {
public:
    MouseInput();                      // 0x4b6ac0: installs the hook for the first instance
    ~MouseInput();                     // 0x4b6bf0: removes it with the last
    Vec2* GetPosition();               // 0x4243c0: &cursor
    void SetPosition(Vec2* position);  // 0x4b6d00: moves the system cursor there
    // include/mouse_cursor.h declares `static Vec2 cursor;` (0x57ba00). Declaring it here breaks the match.
};

// winmain.cpp
extern ControllerInput* g_controllerInput;  // 0x56b0b4
extern KeyboardInput* g_keyboardInput;  // 0x56b0bc
extern MouseInput* g_mouseInput;  // 0x56b0c0

// The state of the keys and mouse buttons.
extern unsigned char g_keyPressed[0x100]; // 0x57ba28: key states, indexed by virtual-key code
extern int g_leftButtonPressed, g_rightButtonPressed;  // 0x57ba20, 0x57ba24
void SetKeyRepeatEnabled(int value);

#endif
