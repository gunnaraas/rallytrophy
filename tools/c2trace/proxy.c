#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
typedef int (__stdcall *INV)(int,int,int); typedef int (__stdcall *AB)(int);
static HMODULE real; static FILE* out; static int lo,hi; 
static unsigned addrs[256]; static unsigned char saved[256]; static int n; static int pending=-1; static unsigned watch,won,wcount,wat;
#define W(p,o) (*(unsigned*)((char*)(p)+(o)))
#define B(p,o) (*(unsigned char*)((char*)(p)+(o)))
#define H(p,o) (*(unsigned short*)((char*)(p)+(o)))
static int bad(unsigned p){ return p<0x10000 || IsBadReadPtr((void*)p,0x30); }
static void opnd(unsigned o,int d){
  int k; if(bad(o)||d>6){fprintf(out,"?%x",o);return;}
  k=B(o,8);
  if(k==1||k==2){ unsigned y=W(o,0x14); fprintf(out,"%s%x:%x",k==1?"t":"r",y,W(o,4)); if(!bad(y))fprintf(out,"{%d/%d}",W(y,0x1c),B(y,4)); }
  else if(k==7) fprintf(out,"#%x",W(o,0x18));
  else if(k==6){ fprintf(out,"[%x sym%x +%x",W(o,4),W(o,0x14),W(o,0x24));
    if(W(o,0x28)){fprintf(out," B=");opnd(W(o,0x28),d+1);} if(W(o,0x2c)){fprintf(out," I=");opnd(W(o,0x2c),d+1);} fprintf(out," s%x]",W(o,0x30)); }
  else fprintf(out,"<k%d op%x %x %x>",k,W(o,4),W(o,0x14),W(o,0x18));
  fprintf(out,".%x~%x",H(o,0xa),W(o,0xc));
}
static void dump(unsigned f,unsigned at){
  unsigned t,s,base; int c=0,line=0,g=0; 
  if(bad(f)||bad(W(f,8))||bad(W(W(f,8),4)))return;
  base=W(f,0x24); t=W(W(W(f,8),4),0x20);
  for(;t&&!bad(t)&&c<200000;t=W(t,0xc),c++){
    if((B(t,9)&1)&&H(t,0x10)) line=base+H(t,0x10);
    if(line<lo||line>hi)continue;
    if(!g++)fprintf(out,"@@ %x %d\n",at,wcount);
    fprintf(out,"%d %x op%x k%d.%x: ",line,t,W(t,4),B(t,8),H(t,0xa));
    if(B(t,9)&1){ if(W(t,0x1c))opnd(W(t,0x1c),0); fprintf(out," <- "); for(s=W(t,0x18);s&&!bad(s);s=W(s,0)){opnd(s,0);fprintf(out,", ");} }
    fprintf(out,"\n"); }
  fflush(out);
}
static void put(unsigned a,unsigned char b){DWORD o; VirtualProtect((void*)a,1,PAGE_EXECUTE_READWRITE,&o); *(unsigned char*)a=b;}
static LONG WINAPI veh(EXCEPTION_POINTERS* e){
  int i; DWORD c=e->ExceptionRecord->ExceptionCode; unsigned a=(unsigned)e->ExceptionRecord->ExceptionAddress;
  if(c==EXCEPTION_BREAKPOINT){ for(i=0;i<n;i++) if(addrs[i]==a){ dump(e->ContextRecord->Ecx,a); wcount++; if(watch){ if(wcount>=wat){ e->ContextRecord->ContextFlags|=0x10010; e->ContextRecord->Dr0=watch; e->ContextRecord->Dr7=0xD0001; } } put(a,saved[i]); pending=i; e->ContextRecord->Eip=a; e->ContextRecord->EFlags|=0x100; return -1; } }
  if(c==EXCEPTION_SINGLE_STEP&&(e->ContextRecord->Dr6&1)){ unsigned* sp=(unsigned*)e->ContextRecord->Esp; int j,k=0;
    fprintf(out,"W%d eip=%x val=%x stk:",wcount,e->ContextRecord->Eip,*(unsigned*)watch); for(j=0;j<160&&k<14;j++){ if(IsBadReadPtr(sp+j,4))break; if(sp[j]>0x10701000&&sp[j]<0x10798400&&B(sp[j]-5,0)==0xe8){fprintf(out," %x",sp[j]);k++;} }
    if(*(unsigned*)watch&&!bad(*(unsigned*)watch)){fprintf(out," | ");opnd(*(unsigned*)watch,0);if(W(*(unsigned*)watch,0)){fprintf(out," , ");opnd(W(*(unsigned*)watch,0),0);}} fprintf(out,"\n"); fflush(out);
    e->ContextRecord->Dr6=0; if(pending<0)return -1; }
  if(c==EXCEPTION_SINGLE_STEP&&pending>=0){ put(addrs[pending],0xcc); pending=-1; return -1; }
  return 0;
}
static void init(void){
  char p[600],*q; char* e; if(real)return;
  GetModuleFileName(GetModuleHandle("c2.dll"),p,500); q=strrchr(p,'\\'); strcpy(q+1,"c2real.dll"); real=LoadLibrary(p);
  { FILE* f=fopen("c2t.cfg","r"); static char hk[4000],o[300]; if(!f||!real)return; fscanf(f,"%299s %d %d %x %d %3999s",o,&lo,&hi,&watch,&wat,hk); fclose(f); out=fopen("c2t.out","w"); e=hk; if(!out)return; }
  { typedef void* (WINAPI*V)(ULONG,void*); V v=(V)GetProcAddress(GetModuleHandle("kernel32.dll"),"AddVectoredExceptionHandler"); v(1,veh); }
  fprintf(out,"base %x\n",(unsigned)real);
  for(e=strtok(e,",");e;e=strtok(0,",")){ addrs[n]=strtoul(e,0,16); saved[n]=*(unsigned char*)addrs[n]; put(addrs[n],0xcc); n++; }
  fflush(out);
}
int __stdcall InvokeCompilerPass(int a,int b,int c){ init(); return ((INV)GetProcAddress(real,"_InvokeCompilerPass@12"))(a,b,c); }
int __stdcall AbortCompilerPass(int a){ init(); return ((AB)GetProcAddress(real,"_AbortCompilerPass@4"))(a); }
