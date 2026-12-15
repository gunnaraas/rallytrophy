// Window message pump FUN_004b69f0. 2026-12-14 (iteration 173): split from unk_4b2530.cpp: the lone function between pairs 0x4b69c0 and 0x4b6a90.
#include "unk_4b2530.h"
#include <math.h>
#include <string.h>
#include "unk_468c40.h"
#include "unk_41c390.h"
#include "unk_40c280.h"
extern int DAT_0050243c;
extern MSG DAT_0057b9d8;
extern BOOL (WINAPI *DAT_004e1198)(LPMSG,HWND,UINT,UINT,UINT);
extern LRESULT (WINAPI *DAT_004e1194)(const MSG*);
extern BOOL (WINAPI *DAT_004e1190)(const MSG*);
extern void (__cdecl *DAT_0059b2f8)();
// FUNCTION: RALLYTROPHY 0x4b69f0
int __cdecl PumpMessages(int wait)
{
    if(!DAT_0050243c)return 0;
    BOOL (WINAPI *peek)(LPMSG,HWND,UINT,UINT,UINT)=DAT_004e1198;
    BOOL (WINAPI *translate)(const MSG*)=DAT_004e1190;
    LRESULT (WINAPI *dispatch)(const MSG*)=DAT_004e1194;
    int waiting=wait!=0;
    int r;
    while((r=peek(&DAT_0057b9d8,0,0,0,1))==1 || waiting) {
        if(r) {
            if(DAT_0057b9d8.message==0x12) {DAT_0050243c=0;DAT_0057b9f4=1;break;}
            translate(&DAT_0057b9d8);dispatch(&DAT_0057b9d8);
        } else if(waiting) {
            if(*(char*)(wait+0x28))break;
            DAT_0059b2f8();
        }
    }
    return DAT_0050243c;
}

