// Window message pump FUN_004b69f0. 2026-12-14 (iteration 173): split from unk_4b2530.cpp: the lone function between pairs 0x4b69c0 and 0x4b6a90.
// Formerly src/unk_4b69f0.cpp.
#include "triangle_projection_includes.h"
#include <math.h>
#include <string.h>
#include "car_body_integration.h"
#include "stage_cell.h"
int g_messageLoopRunning = 1;  // 0x50243c
// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
char g_quitRequested;  // 0x57b9f4
MSG g_message;  // 0x57b9d8
// FUNCTION: RALLYTROPHY 0x4b69f0
// 2026-12-24 (iteration 341): the argument is the RenderDevice (m_active, was a raw offset). Previous lines: commit a8c87605.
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

