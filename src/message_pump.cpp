// PumpMessages, the window message pump.
#include <math.h>
#include <string.h>
#include "car_body_integration.h"
int g_messageLoopRunning = 1;  // 0x50243c
// These two definitions must stay in this order for the match.
char g_quitRequested;  // 0x57b9f4
MSG g_message;  // 0x57b9d8
// Handles the waiting window messages. Returns 0 once WM_QUIT (0x12) came. `wait` is 0 or the RenderDevice: with a
// device, blocks until it is active again (m_active).
// FUNCTION: RALLYTROPHY 0x4b69f0
int __cdecl PumpMessages(int wait)
{
    if(!g_messageLoopRunning)return 0;
    BOOL (WINAPI *peek)(LPMSG,HWND,UINT,UINT,UINT)=PeekMessageA;
    BOOL (WINAPI *translate)(const MSG*)=TranslateMessage;
    LRESULT (WINAPI *dispatch)(const MSG*)=DispatchMessageA;
    int waiting=wait!=0;
    int r;
    while((r=peek(&g_message,0,0,0,1))==1 || waiting) {
        if(r) {
            if(g_message.message==0x12) {g_messageLoopRunning=0;g_quitRequested=1;break;}
            translate(&g_message);dispatch(&g_message);
        } else if(waiting) {
            if(((RenderDevice*)wait)->m_active)break;
            WaitMessage();
        }
    }
    return g_messageLoopRunning;
}

