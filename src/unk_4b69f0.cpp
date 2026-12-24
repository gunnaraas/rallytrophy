// Window message pump FUN_004b69f0. 2026-12-14 (iteration 173): split from unk_4b2530.cpp: the lone function between pairs 0x4b69c0 and 0x4b6a90.
#include "unk_4b2530.h"
#include <math.h>
#include <string.h>
#include "unk_468c40.h"
#include "unk_41c390.h"
#include "unk_40c280.h"
extern int g_messageLoopRunning;  // 0x50243c
extern MSG g_message;  // 0x57b9d8
extern BOOL (WINAPI *DAT_004e1198)(LPMSG,HWND,UINT,UINT,UINT);
extern LRESULT (WINAPI *DAT_004e1194)(const MSG*);
extern BOOL (WINAPI *DAT_004e1190)(const MSG*);
extern void (__cdecl *DAT_0059b2f8)();
// FUNCTION: RALLYTROPHY 0x4b69f0
int __cdecl PumpMessages(int wait)
{
    if(!g_messageLoopRunning)return 0;
    BOOL (WINAPI *peek)(LPMSG,HWND,UINT,UINT,UINT)=DAT_004e1198;
    BOOL (WINAPI *translate)(const MSG*)=DAT_004e1190;
    LRESULT (WINAPI *dispatch)(const MSG*)=DAT_004e1194;
    int waiting=wait!=0;
    int r;
    while((r=peek(&g_message,0,0,0,1))==1 || waiting) {
        if(r) {
            if(g_message.message==0x12) {g_messageLoopRunning=0;g_quitRequested=1;break;}
            translate(&g_message);dispatch(&g_message);
        } else if(waiting) {
            if(*(char*)(wait+0x28))break;
            DAT_0059b2f8();
        }
    }
    return g_messageLoopRunning;
}

