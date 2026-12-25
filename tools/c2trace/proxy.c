#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
typedef int (__stdcall *INV)(int,int,int); typedef int (__stdcall *AB)(int);
static HMODULE real; static FILE* out; static int lo,hi; 
static unsigned addrs[256]; static unsigned char saved[256]; static int n; static int pending=-1; static unsigned watch,won,wcount,wat;
#define W(p,o) (*(unsigned*)((char*)(p)+(o)))
#define B(p,o) (*(unsigned char*)((char*)(p)+(o)))
#define H(p,o) (*(unsigned short*)((char*)(p)+(o)))
static int bad(unsigned p){ return p<0x10000 || IsBadReadPtr((void*)p,0x10); }
static void opnd(unsigned o,int d){
  int k; if(bad(o)||d>6){fprintf(out,"?%x",o);return;}
  k=B(o,8);
  if(k==1||k==2){ unsigned y=W(o,0x14); fprintf(out,"%s%x:%x",k==1?"t":"r",y,W(o,4)); if(!bad(y))fprintf(out,"{%d/%d",W(y,0x1c),B(y,4)); if(!bad(y)&&!bad(W(y,8))&&W(y,8)!=y)fprintf(out,"^%d",W(W(y,8),0x1c)); if(!bad(y))fprintf(out,"}"); }
  else if(k==7) fprintf(out,"#%x",W(o,0x18));
  else if(k==6){ fprintf(out,"[%x sym%x +%x",W(o,4),W(o,0x14),W(o,0x24));
    if(W(o,0x28)){fprintf(out," B=");opnd(W(o,0x28),d+1);} if(W(o,0x2c)){fprintf(out," I=");opnd(W(o,0x2c),d+1);} fprintf(out," s%x]",W(o,0x30)); }
  else if(k==4&&W(o,4)==0x154&&!bad(W(o,0x14))) fprintf(out,"->%x",W(W(o,0x14),0x32)); /* iteration 304: a jump's target label instruction */
  else if(k==11&&W(o,4)==0x159){ unsigned l=((unsigned(__fastcall*)(unsigned))0x10703686)(W(o,0x14)); int c=0; fprintf(out,"<set %x:",W(o,0x14)); /* 2026-12-22 (iteration 302): the symbols an asm or call operand stands for */
    for(;l&&!bad(l)&&c<40;l=W(l,0),c++) if(!bad(W(l,4))&&B(W(l,4),4)==12){ unsigned g=W(W(l,4),0x30); fprintf(out," ("); for(;g&&!bad(g)&&c<40;g=W(g,0),c++) if(!bad(W(g,4))) fprintf(out," %d/%d",W(W(g,4),0x1c),B(W(g,4),4)); fprintf(out,")"); } else if(!bad(W(l,4))) fprintf(out," {%d/%d^%d}",W(W(l,4),0x1c),B(W(l,4),4),bad(W(W(l,4),8))?-1:(int)W(W(W(l,4),8),0x1c)); fprintf(out,">"); }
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
/* iteration 302: stack.c. Hook 1074b617 lists the slot candidates in allocation order (size, reference count, interference set);
   hook 10733ce3 (the return from it) lists the slots with their members and the offset each symbol got. */
static unsigned fn;
static void bits(unsigned set){ unsigned w; int i; if(bad(set))return; for(w=W(set,0);w&&!IsBadReadPtr((void*)w,12);w=W(w,4)) for(i=0;i<32;i++) if(W(w,8)>>i&1)fprintf(out," %d",W(w,0)*32+i); }
static void slots(int done){
  unsigned s,k,i; if(bad(fn))return; fprintf(out,"@S %s line %d flags %x total %d\n",done?"slots":"candidates",W(fn,0x24),W(fn,0x34),W(0x1079f1fc,0));
  if(!done) for(s=W(0x1079f220,0);s&&!bad(s);s=W(s,0x2c)){ fprintf(out,"  %d sym{%d/%d} size %d refs %d il %x x:",W(s,0x38),W(s,0x1c),B(s,4),W(s,0x20),W(s,0x34),W(s,0)); bits(W(W(0x1079f204,0)+4*W(s,0x38),0)); fprintf(out,"\n"); }
  else for(k=0;k<W(0x1079f224,0);k++){ s=W(0x1079f228,0)+k*0x14; fprintf(out,"  slot %d size %d refs %d members:",k,W(s,8),W(s,12)); bits(W(s,0)); fprintf(out,"\n"); }
  if(done) for(s=W(0x1079f220,0);s&&!bad(s);s=W(s,0x2c)) fprintf(out,"  %d sym{%d/%d} at %d\n",W(s,0x38),W(s,0x1c),B(s,4),(!bad(W(s,0))&&B(s,4)==4)?W(W(s,0),0xc):W(s,0x28));
  fflush(out);
}
/* iteration 302: the list scheduler. Hook 1073b176 (one call per cycle, cycle number in ecx) prints the ready list in pick order:
   priority now/original, earliest cycle, input order, instruction. Only lines lo..hi of the function given to 10733b7b. */
static void ready(unsigned cyc){
  unsigned n,t,o; int c=0,ln; n=W(0x1079f278,0); fprintf(out,"@R %u:",cyc);
  for(;n&&!bad(n)&&c<40;n=W(n,0x10),c++){ t=W(n,0x1c); if(!t){fprintf(out," | end");continue;}
    fprintf(out," | p%u/%u e%u #%u %x op%x",W(n,0x2c),W(n,0x28),W(n,0x30),H(n,0x36),t,W(t,4));
    if(B(t,9)&1){ fprintf(out," "); if(W(t,0x1c))opnd(W(t,0x1c),4); fprintf(out,"<-"); for(o=W(t,0x18);o&&!bad(o);o=W(o,0))opnd(o,4); } }
  fprintf(out,"\n"); fflush(out);
}
/* iteration 303: inline.c. One line per inline decision, indented by depth. Hooks: 107180fd (function start), 107181a8 (expansion of one body: depth,
   budget), 107181e3 (its number of candidate sites), 1071870d (a site is judged), 10718765 (accepted), 10718890 (what the nested expansions used),
   10718bf5 (candidate refused before the count: flags), 10762258 (body read, then dropped). */
static char* nm(unsigned s){ return bad(s)?"?":(IsBadStringPtr((char*)W(s,0x18),400)?"?":(char*)W(s,0x18)); }
static int idep; static int skipn=-1,sk[50][2],kth,fnok;
static int inl(unsigned a,CONTEXT* c){
  unsigned* sp=(unsigned*)c->Esp; int k;
  if(a==0x107180fd&&GetFileAttributes("globals.on")!=0xFFFFFFFF){ FILE* g; char p[99]; static int no; sprintf(p,"g%d.bin",no); g=fopen(p,"wb"); fwrite((void*)0x10799000,1,26324,g); fwrite((void*)0x107ab000,1,224,g); fwrite((void*)0x107ac000,1,9328,g); fclose(g); fprintf(out,"@G %d %s\n",no++,nm(W(c->Ecx,0))); } /* every global of c2 at the start of a function: compare two runs to find state left by the function before */
  /* 2026-12-24 (iteration 344), causal tests only: skip.txt "NAME_PART K N [K N ...]" takes N unused shared-expression temporaries right after the K-th one of the function (list 10707e6a too;
     no @E lines then); size.txt "NAME_PART N" sets the caller's node count before the inline budget is computed. */
  if(a==0x107180fd){ FILE* g=fopen("skip.txt","r"); char p[300]; if(fnok)fprintf(out,"@Z temps %d\n",kth); fnok=0; if(g){ skipn=0; if(fscanf(g,"%299s",p)==1&&strstr(nm(W(c->Ecx,0)),p)){ fnok=1; kth=0; } while(skipn<50&&fscanf(g,"%d %d",&sk[skipn][0],&sk[skipn][1])==2)skipn++; fclose(g);} }
  if(a==0x107180fd){ FILE* g=fopen("size.txt","r"); char p[300]; int v; if(g){ while(fscanf(g,"%299s %d",p,&v)==2) if(strstr(nm(W(c->Ecx,0)),p)) *(short*)(W(c->Ecx,0)+0x6d)=(short)v; fclose(g); } }
  if(a==0x107180fd){ FILE* g=fopen("poke.txt","r"); char p[300]; unsigned x,v; if(g){ while(fscanf(g,"%299s %x %x",p,&x,&v)==3) if(strstr(nm(W(c->Ecx,0)),p)) W(x,0)=v; fclose(g); } } /* poke.txt "NAME_PART ADDR VALUE": sets a global at the start of a function (a causal test only) */
  if(a==0x107180fd){ unsigned f=W(c->Ecx,0); fprintf(out,"@I FUNCTION %s size %d budget %d flags %x eh %x speed %d esp %d\n",nm(f),(int)(short)H(f,0x6d),(int)(short)H(f,0x6d)*2<1000?1000:(int)(short)H(f,0x6d)*2,W(f,0x73),W(c->Ecx,0x34)&0x18000,W(0x107ac0b4,0),W(0x107ac388,0)); }
  else if(a==0x107181a8){ idep=c->Edx; fprintf(out,"@I%*s body depth %d budget %d of %s\n",idep*2,"",idep,(int)sp[1],nm(W(c->Ecx,0))); }
  else if(a==0x107181e3) fprintf(out,"@I%*s sites %d\n",idep*2,"",(int)sp[9]);
  else if(a==0x1071870d){ unsigned f=c->Edi,t=c->Ebp; int b=(int)sp[18],s=(int)(short)H(f,0x6d); idep=sp[13]; k=(W(f,0x73)&0x2000)!=0;
    fprintf(out,"@I%*s line %d site-left %d size %d budget %d total %d %s%s -> %s\n",idep*2,"",(int)(W(sp[7],0x24)+H(t,0x10)),(int)sp[12],s,b,(int)W(0x1079f234,0),k?"FORCE ":"",nm(f),
      (int)c->Esi!=(int)c->Edx?"CALL (argument count)":idep>(int)(W(c->Ebx,8)&255)?"CALL (depth)":k?"inline":(b<s&&s>40)?"CALL (budget)":(int)W(0x1079f234,0)>35000?"CALL (total)":"inline"); }
  else if(a==0x10718765) fprintf(out,"@I%*s accepted\n",idep*2,"");
  else if(a==0x10718890){ idep=sp[13]; fprintf(out,"@I%*s nested used %d\n",idep*2,"",(int)c->Eax); }
  else if(a==0x10718bf5) fprintf(out,"@I%*s refused %s flags %x attr %x size %d\n",idep*2,"",nm(c->Edi),W(c->Edi,0x73),W(c->Edi,0x14),(int)(short)H(c->Edi,0x6d));
  /* iteration 304: jump cleanup. 1071e1ed: size test of a jump/jump cross-jump that matched only partly (ebx = matched bytes, eax = limit); 1071e235: such a merge
     is done (ebp = the jump whose copy goes, ebx = the jump whose copy stays); 1070429b: a jump gets a new target (ecx = jump, edx = target; caller printed);
     10735067: one round of the cleanup loop; 10736945: end of the size count of a block that a jump could copy (caller compares with 20 in speed mode). */
  else if(a==0x1071e1ed) fprintf(out,"@J cross size %d limit %d stays line %d goes line %d\n",(int)c->Ebx,(int)c->Eax,(int)H(c->Ebp,0x10),(int)H(sp[4],0x10));
  else if(a==0x10736945) fprintf(out,"@J copy of block %x (line %d): size %d limit %d esp %d\n",c->Ebx,(int)H(c->Ebx,0x10),(int)c->Ebp,(int)c->Eax,(int)W(0x107ac388,0));
  else if(a==0x1071e235) fprintf(out,"@J merged: goes %x line %d stays %x line %d\n",c->Ebp,(int)H(c->Ebp,0x10),c->Ebx,(int)H(c->Ebx,0x10));
  else if(a==0x1070429b) fprintf(out,"@J retarget %x op%x cond %d line %d -> %x from %x\n",c->Ecx,W(c->Ecx,4),W(c->Ecx,0x20)!=0,(int)H(c->Ecx,0x10),c->Edx,sp[0]);
  else if(a==0x10762258) fprintf(out,"@I%*s dropped after reading\n",idep*2,"");
  else return 0;
  fflush(out); return 1;
}
/* iteration 303: check of the colouring priority. Hook 10725b42 (runs right after the priority pass 0x10724b25; edx = register class, [esp+4] = set of new webs)
   recomputes web +0xc as the sum over blocks of  freq * n * (reference weights in the block, or -1 if the web is only live through it),
   n = number of distinct webs referenced in the block, and prints it beside the real value (@P). */
typedef unsigned (__fastcall *F2)(unsigned,unsigned); typedef unsigned (__fastcall *F1)(unsigned);
static int inset(unsigned set,unsigned x){ unsigned q=bad(set)?0:W(set,0); for(;q&&!IsBadReadPtr((void*)q,12);q=W(q,4)) if(W(q,0)==(x&~31u)&&(W(q,8)>>(x&31)&1))return 1; return 0; }
static int isnew(unsigned w,unsigned set){ return !W(w,0x10)&&inset(set,W(w,0x1c)); }
static unsigned vfn; static void prio(unsigned f,unsigned cls,unsigned set){
  static unsigned webs[4000]; static int sum[4000],pr[4000],wt[4000],refs[4000]; int nw=0,i,j,n,fr,blk=0; unsigned b,t,o,q,w,seen[600]; int isdst,v,speed=(int)W(0x107ac0b4,0);
  for(q=bad(set)?0:W(set,0);q&&!IsBadReadPtr((void*)q,12);q=W(q,4)) for(i=0;i<32;i++) if((W(q,8)>>i&1)&&nw<4000){ webs[nw]=((F1)0x107258da)(W(q,0)+i); pr[nw]=wt[nw]=refs[nw]=0; nw++; }
  for(b=W(W(f,8),0);b&&!bad(b);b=W(b,0),blk++){ n=0; fr=speed?1<<(B(b,0x6e)&31):1; for(i=0;i<nw;i++)sum[i]=0; { static char hit[4000]; for(i=0;i<nw;i++)hit[i]=0;
    for(t=W(b,0x1c);t&&t!=W(b,0x20);t=W(t,0)) if(B(t,9)&1) for(isdst=0;isdst<2;isdst++) for(o=W(t,isdst?0x1c:0x18);o&&!bad(o);o=W(o,0)) if(B(o,8)==1&&W(0x107a09bc,(H(o,0xa)>>12)*4)==cls){
      w=W(W(o,0x18),8); if(bad(w)||B(w,4)!=2)continue; for(j=0;j<n&&seen[j]!=w;j++); if(j==n&&n<600)seen[n++]=w; if(!isnew(w,set))continue; for(i=0;i<nw&&webs[i]!=w;i++); if(i==nw)continue; hit[i]=1;
      if(!isdst){ if(W(t,4)==0x164){ fprintf(out,"@Q reload web %d line %d freq %d n-block %d\n",W(w,0x1c),(int)H(t,0x10),fr,blk); wt[i]-=((F1)0x10725b22)(W(o,0x14))*fr; continue; } v=((F2)0x107254f6)(t,o); v=v?((F2)0x10725751)(t,W(o,0x14)):((F1)0x107254dc)(W(o,0x14)); }
      else { if(W(t,4)==0x163){ fprintf(out,"@Q spill web %d line %d freq %d n-block %d\n",W(w,0x1c),(int)H(t,0x10),fr,blk); wt[i]-=((F1)0x107254dc)(W(o,0x14))*fr; continue; } v=((F2)0x107254f6)(t,o); v=!v?((F1)0x10725b22)(W(o,0x14)):(B(o,0x10)&15)?0:((F2)0x10725751)(t,W(o,0x14)); }
      fprintf(out,"@Q {%d/%d} web %d line %d op%x %s v %d freq %d n-block %d\n",W(W(w,0),0x1c),B(W(w,0),4),W(w,0x1c),(int)H(t,0x10),W(t,4),isdst?"def":"use",v,fr,blk); /* 2026-12-22 (iteration 307): one line per counted reference */
      sum[i]+=v; wt[i]+=v*fr; refs[i]++; }
    for(i=0;i<nw;i++) if(hit[i]) pr[i]+=n*fr*sum[i]; else if(inset(W(b,0x40),W(webs[i],0x1c))&&inset(W(b,0x44),W(webs[i],0x1c))) pr[i]-=n*fr; } }
  for(i=0;i<nw;i++){ w=webs[i]; fprintf(out,"@P %s {%d/%d} web %d prio %d calc %d weight %d calc %d refs %d calc %d\n",pr[i]==(int)W(w,0xc)&&wt[i]==(int)W(w,0x3c)?"ok":"BAD",W(W(w,0),0x1c),B(W(w,0),4),W(w,0x1c),W(w,0xc),pr[i],W(w,0x3c),wt[i],W(w,0x24),refs[i]); } fflush(out);
}
/* 2026-12-23 (iteration 321): hook 107204d6 (a set of webs is about to be split; ecx = function, edx = set) prints the regions the split will use: `@V split` with the webs,
   then one line per block: number, first and last line, registers taken in the block, webs of the set that are live there, and the spill markers (`^` block start, `$` block end or inside) with their webs. */
static void setout(unsigned set,unsigned only){ unsigned q=bad(set)?0:W(set,0); int i; for(;q&&!IsBadReadPtr((void*)q,12);q=W(q,4)) for(i=0;i<32;i++) if((W(q,8)>>i&1)&&(!only||inset(only,W(q,0)+i))) fprintf(out," %d",W(q,0)+i); }
/* hook 10721785 (functions of 100 blocks or more, three webs or more): the region number given to each block (`@V regions b:r ...`); needs 10725b42 before it for the function */
static void regions(void){ unsigned b,q; int blk=0; fprintf(out,"@V regions"); for(b=vfn?W(W(vfn,8),0):0;b&&!bad(b);b=W(b,0),blk++) if(W(b,0x38)){ fprintf(out," %d:%d(",blk,W(b,0x38)); for(q=W(b,8);q&&!bad(q);q=W(q,4)){ unsigned x; int j=0; for(x=W(W(vfn,8),0);x&&x!=W(q,8);x=W(x,0))j++; fprintf(out,"<%d",j); } fprintf(out,")"); } fprintf(out,"\n"); fflush(out); }
static void split(unsigned f,unsigned set){ unsigned b,t,l1,l2; int blk=0; fprintf(out,"@V split"); setout(set,0); fprintf(out,"\n");
  for(b=W(W(f,8),0);b&&!bad(b);b=W(b,0),blk++){ l1=l2=0; for(t=W(b,0x1c);t&&t!=W(b,0x20);t=W(t,0)) if(B(t,9)&1){ if(!l1)l1=H(t,0x10); l2=H(t,0x10); }
    fprintf(out,"@V b%d L%d-%d used",blk,l1,l2); setout(W(b,0x4c),0); fprintf(out," live"); setout(W(b,0x48),set);
    for(t=W(b,0x1c);t&&!bad(t);t=W(t,0)){ if(B(t,8)==0x1b&&!bad(W(t,0x14))){ fprintf(out,t==W(b,0x1c)||t==W(W(b,0x1c),0)?" ^":" $"); setout(W(t,0x14),set); } if(t==W(b,0x20))break; } fprintf(out,"\n"); } fflush(out); }
/* iteration 304: check of the scheduling priority. Hook 1073af90 (start of the list scheduler for one region; ecx = graph) prints the graph: one @N line per
   instruction (real / computed latency, height, priority) and its outgoing edges as >input:type:delay:computed delay:fold.
   priority = (height + number of outgoing edges) * 1024 + 32768 if a source is memory + (feeds the flags of a conditional jump << 23) + 1 for an x87 store.
   height   = max over outgoing edges (delay + height of the target) + 1; the end node has height 0.   Hook 1073b669 prints each picked instruction (@K). */
static int memop(unsigned o){ for(;o&&!bad(o);o=W(o,0)) if(B(o,8)==6||B(o,8)==2) return 1; return 0; }
static int lat(unsigned t){ unsigned op; int ms,md,l; if(!t||!(B(t,9)&1))return 0; op=W(t,4); ms=memop(W(t,0x18)); md=memop(W(t,0x1c)); l=op<0x144?(int)W(W(0x10799278,0)+op*12,0):0;
  if(op==0xc||op==0xd||op==0x1e||op==0x21||op==0x23||op==0x24||op==0xb9||op==0xba||(op>=0x2c&&op<=0x34)) l+=md?2:ms?1:0;
  else if(op==0x1f||op==0x20){ int z=H(W(t,0x1c),0xa)&0xfff; l+=z==1?0:z==2?8:24; } else if(op>=0x27&&op<=0x2b) l+=B(W(W(t,0x18),0),8)==1?3:md?2:0; else if(op==0x62||op==0x63||op==0xd9||(op>=0x11c&&op<=0x12b)) l+=md; return l; }
/* a named local whose address is not taken (operand kind 2, storage 3 / 4 / 5, symbol flag +5 & 2 clear): only these get a store-to-load delay of 1 */
static int plain(unsigned o){ unsigned s; if(B(o,8)!=2)return 0; s=W(o,0x14); return !bad(s)&&B(s,4)>=3&&B(s,4)<=5&&!(B(s,5)&2)&&!(W(0x107adfe0,0)&&((unsigned(__fastcall*)(unsigned))0x1071d788)(s)); }
static int rbase(unsigned o){ return B(o,8)==1&&!bad(W(o,0x18))?W(W(o,0x18),8):0; }
static int edel(unsigned e){ unsigned fn_=W(e,8),tn=W(e,0xc),f=W(fn_,0x1c),t=W(tn,0x1c),ty=W(e,0x10),a,b,m,k,i; int d=0,v;
  if(!f||!t)return 0;
  if((ty&1)&&W(f,4)!=0x162){ /* register read after write: the latency of the writer, + 6 if a narrower register was written than is read (partial register stall) */
    for(a=W(f,0x1c);a&&!bad(a);a=W(a,0)) if(rbase(a)) for(b=W(t,0x18);b&&!bad(b);b=W(b,0)) if(rbase(b)==rbase(a)){
      for(m=W(fn_,0),k=0;m&&m!=tn&&!k;m=W(m,0)) if((i=W(m,0x1c))!=0&&(B(i,9)&1)) for(i=W(i,0x1c);i&&!bad(i);i=W(i,0)) if(rbase(i)==rbase(a)&&(int)W(W(i,0x18),0x20)>=(int)W(W(b,0x18),0x20)) k=1;
      if(!k){ v=lat(f)+((int)W(W(a,0x18),0x20)<(int)W(W(b,0x18),0x20)?6:0); if(v>d)d=v; } }
    a=W(f,0x1c); if(a&&(H(a,0xa)&0xf000)==0x4000&&B(a,8)==1&&W(f,4)!=0xe) for(m=W(fn_,0),k=0;m&&!k;m=W(m,0)){ if(!(i=W(m,0x1c)))break; /* x87: also the first instruction that uses the value itself */
      if((B(i,9)&1)&&((H(i,0xa)&0xf000)==0x4000||B(i,8)==0xe)) for(b=W(i,0x18);b&&!bad(b);b=W(b,0)) if(B(b,8)==1&&W(W(b,0x14),8)==W(W(a,0x14),8)){ k=1; if(m==tn&&lat(f)>d)d=lat(f); break; } } }
  if((ty&0x80001)==0x80001) return 1; /* producer of the condition of the closing jump */
  if((ty&0x20)&&d<1) for(a=W(f,0x1c);a&&!bad(a);a=W(a,0)) if(plain(a)) for(b=W(t,0x18);b&&!bad(b);b=W(b,0)) if(plain(b)&&W(W(a,0x14),8)==W(W(b,0x14),8)) d=1;
  return d; }
static void graph(unsigned g){
  static int ht[4000]; unsigned m,e,first=W(g,0),end=W(g,4); int i,h,c,pr,k=0; unsigned t;
  fprintf(out,"@D %s region\n",bad(fn)?"?":nm(W(fn,0)));
  ht[H(end,0x36)%4000]=0;
  for(m=W(end,4);m&&m!=first;m=W(m,4)){ h=0; for(e=W(m,0xc);e&&!bad(e);e=W(e,0)){ i=edel(e)+ht[H(W(e,0xc),0x36)%4000]; if(i>h)h=i; } ht[H(m,0x36)%4000]=h+1; }
  for(m=first;m&&!IsBadReadPtr((void*)m,0x3c)&&k<4000;m=W(m,0),k++){ t=W(m,0x1c); h=m==end?0:ht[H(m,0x36)%4000]; c=0; for(e=W(m,0xc);e&&!bad(e);e=W(e,0)) if(!(W(e,0x10)==1&&!(B(e,0x16)&0x1f)&&H(e,0x14)&&!edel(e)))c++; /* edges added by the address folding (1073a9fb) of a later node come after this node was rated */
    if(m==first||m==end){ fprintf(out,"@N xx #%u %s npred %u fold %u edges",H(m,0x36),m==first?"start":"end",H(m,0x20),H(m,0x24)); }
    else { int fl=0; for(e=W(m,0xc);e&&!bad(e);e=W(e,0)) if((W(e,0x10)&1)&&W(e,0xc)==W(end,4)&&W(W(e,0xc),0x1c)){ unsigned o=W(W(W(e,0xc),0x1c),4); if(o==0xf||o==0x16||o==0x113||o==0x11b)fl=1; }
      pr=(h<<10)+(c<<10)+(((B(t,9)&1)&&memop(W(t,0x18)))?32768:0)+(fl<<23)+(((B(t,9)&1)&&W(t,0x1c)&&(H(W(t,0x1c),0xa)&0xf000)==0x4000&&memop(W(t,0x1c)))?1:0);
      fprintf(out,"@N %s #%u line %d op%x %x prio %u calc %d height %u calc %d lat %u calc %d thr %d unit %d npred %u fold %u nsucc %u edges",pr==(int)W(m,0x28)?"ok":"BAD",H(m,0x36),bad(fn)?0:(int)(W(fn,0x24)+H(t,0x10)),W(t,4),t,W(m,0x28),pr,H(m,0x34),h,B(m,0x38),lat(t),(B(t,9)&1)&&W(t,4)<0x144?(int)W(W(0x10799278,0)+W(t,4)*12+4,0):0,B(m,0x39)&7,H(m,0x20),H(m,0x24),H(m,0x22)); }
    for(e=W(m,0xc);e&&!bad(e);e=W(e,0)) fprintf(out," >%u:%x:%u:%d:%x",H(W(e,0xc),0x36),W(e,0x10),H(e,0x14),edel(e),B(e,0x16)&0x1f);
    if(m!=first&&m!=end&&(B(t,9)&1)){ unsigned o; fprintf(out," | "); for(o=W(t,0x1c);o&&!bad(o);o=W(o,0)){opnd(o,4);fprintf(out,"; ");} fprintf(out,"<- "); for(o=W(t,0x18);o&&!bad(o);o=W(o,0)){opnd(o,4);fprintf(out,"; ");} } fprintf(out,"\n"); if(m==end)break; }
  fflush(out);
}
/* iteration 305: x87 (@X). 1076eced: a commutative operation whose first operand is in memory and whose second is a symbol or value gets its operands swapped
   (edi = the operand moved back, esi = instruction); 10763d93: selection of a two-operand x87 instruction: kinds of its operands (1 value or register, 2 named symbol,
   6 memory, 7..9 constant) and which are expression values already on the stack; 107646cb: a variable was offered a stack position (ebp = web, eax = accepted);
   10765d51: where the accepted web (edx) dies: its pop is put after that instruction (depth = expression values left on the stack after it, 0 unless a spill or edge);
   107664e9: fxch st(edx) put before instruction ecx. */
static int xval(unsigned o){ unsigned y; return B(o,8)==1&&!bad(y=W(o,0x14))&&B(y,4)==3&&W(y,0x14); }
static int xln(unsigned t){ return bad(fn)?H(t,0x10):(int)(W(fn,0x24)+H(t,0x10)); }
static int x87(unsigned a,CONTEXT* c){
  unsigned o,e,w,l,t;
  if(a==0x1076eced){ fprintf(out,"@X swap line %d %x op%x: ",xln(c->Esi),c->Esi,W(c->Esi,4)); opnd(c->Edi,4); fprintf(out," goes behind "); if(W(c->Esi,0x18))opnd(W(c->Esi,0x18),4); fprintf(out,"\n"); }
  else if(a==0x10763d93){ o=W(c->Ecx,0x18); e=bad(o)?0:W(o,0); if(bad(e))return 1; fprintf(out,"@X select line %d %x op%x kinds %d%s %d%s -> %s: ",xln(c->Ecx),c->Ecx,W(c->Ecx,4),B(o,8),xval(o)?"v":"",B(e,8),xval(e)?"v":"",
      xval(o)&&xval(e)?"pop form":xval(o)?"second from memory or variable":xval(e)?"reversed form":"load first"); opnd(o,4); fprintf(out,", "); opnd(e,4); fprintf(out,"\n"); }
  else if(a==0x107646cb){ w=c->Ebp; fprintf(out,"@X web {%d/%d} prio %d weight %d %s\n",W(W(w,0),0x1c),B(W(w,0),4),(int)W(w,0xc),(int)W(w,0x3c),c->Eax?"on the stack":"REFUSED (split)"); }
  else if(a==0x10765d51){ w=c->Edx; for(l=W(w,0x38);l&&!bad(l);l=W(l,0)){ t=W(l,4); fprintf(out,"@X dies {%d/%d} ",W(W(w,0),0x1c),B(W(w,0),4)); if(bad(t))fprintf(out,"?\n"); else if(B(t,8)==0x19)fprintf(out,"at the start of a block\n"); else fprintf(out,"after line %d %x op%x depth %d\n",xln(t),t,W(t,4),B(t,0x13)); } }
  else if(a==0x107664e9){ if(!c->Edx)return 1; fprintf(out,"@X fxch st(%d) before line %d %x op%x from %x\n",(int)c->Edx,xln(c->Ecx),c->Ecx,W(c->Ecx,4),W(c->Esp,0)); }
  else return 0;
  fflush(out); return 1;
}
/* iteration 306: loop optimiser (@H), globlopt.c. 107450d7 gives the function, 10744b4c starts a loop (inner loops first); 10744f84: invariant instruction edi is
   moved to the end of the preheader (0x1079f0ec); 107477ec: product or sum esi of an induction variable (IV) is reduced; 107478c1: start value of the new IV eax is about
   to be put at the end of the preheader; 10747970: it was; 10747b59: its update esi was put behind the update of its base IV; 10754627: IV edx is replaced by another one
   plus an offset; 107486aa: IV eax is tried as the loop test; the addresses in hp[] (inside the per-loop driver 0x10745d75, esi = loop) print preheader and latch there. */
static unsigned hfn;
static const struct { unsigned a; char* n; } hp[]={{0x10745da1,"after hoisting"},{0x10745dd5,"after the first combine"},{0x10745de1,"after strength reduction"},{0x10745dfa,"after copy cleanup"},{0x10745e13,"after the second combine"},
  {0x10745e23,"after address IVs"},{0x10745e3a,"after test replacement"},{0x10745e4a,"after countdown"},{0x10745e5a,"after IV start / step cleanup"},{0x10745e85,"end"}};
static void ins(unsigned t){ unsigned o; fprintf(out,"line %d %x op%x: ",bad(hfn)?H(t,0x10):(int)(W(hfn,0x24)+H(t,0x10)),t,W(t,4)); if(B(t,9)&1){ for(o=W(t,0x1c);o&&!bad(o);o=W(o,0)){opnd(o,4);fprintf(out," ");} fprintf(out,"<- "); for(o=W(t,0x18);o&&!bad(o);o=W(o,0)){opnd(o,4);fprintf(out,", ");} } fprintf(out,"\n"); }
static void blk(char* n,unsigned b){ unsigned t; int c=0; if(bad(b))return; fprintf(out,"@H   %s:\n",n); for(t=W(W(b,0x1c),0);t&&!bad(t)&&t!=W(b,0x20)&&c<200;t=W(t,0),c++){ fprintf(out,"@H     "); ins(t); } }
static int loopx(unsigned a,CONTEXT* c){
  int i; unsigned t;
  if(a==0x107450d7){ if(c->Edx!=hfn){ hfn=c->Edx; } }
  else if(a==0x10744b4c) fprintf(out,"@H LOOP %x of %s\n",c->Ecx,bad(hfn)?"?":nm(W(hfn,0)));
  else if(a==0x10744f84){ fprintf(out,"@H hoist "); ins(c->Edi); }
  else if(a==0x107477ec){ fprintf(out,"@H reduce "); ins(c->Esi); }
  else if(a==0x107478c1) fprintf(out,"@H new IV {%d/%d}\n",W(c->Eax,0x1c),B(c->Eax,4));
  else if(a==0x10747970){ fprintf(out,"@H start "); ins(W(W(0x1079f0ec,0),0xc)); }
  else if(a==0x10747b59){ fprintf(out,"@H update "); ins(c->Esi); fprintf(out,"@H   behind "); ins(((unsigned*)c->Esp)[5]); } /* [esp+0x14] = last instruction of the base's update */
  else if(a==0x10754627){ unsigned* sp=(unsigned*)c->Esp; fprintf(out,"@H combine: IV set by "); ins(c->Edx); fprintf(out,"@H   becomes IV set by "); ins(sp[1]); fprintf(out,"@H   plus "); opnd(sp[2],4); fprintf(out,"\n"); }
  else if(a==0x107486aa){ fprintf(out,"@H test candidate "); ins(c->Eax); }
  else { for(i=0;i<sizeof(hp)/sizeof(hp[0]);i++) if(hp[i].a==a){ t=c->Esi; fprintf(out,"@H %s (loop %x)\n",hp[i].n,t); blk("preheader",W(t,0x10)); blk("latch",W(t,0x18)); break; } if(i==sizeof(hp)/sizeof(hp[0]))return 0; }
  fflush(out); return 1;
}
static void put(unsigned a,unsigned char b){DWORD o; VirtualProtect((void*)a,1,PAGE_EXECUTE_READWRITE,&o); *(unsigned char*)a=b;}
static LONG WINAPI veh(EXCEPTION_POINTERS* e){
  int i; DWORD c=e->ExceptionRecord->ExceptionCode; unsigned a=(unsigned)e->ExceptionRecord->ExceptionAddress;
  if(c==EXCEPTION_BREAKPOINT){ for(i=0;i<n;i++) if(addrs[i]==a){ if(a==0x10733b7b||a==0x10729511||a==0x107645d8)fn=e->ContextRecord->Ecx; if(inl(a,e->ContextRecord)||x87(a,e->ContextRecord)||loopx(a,e->ContextRecord)); else if(a==0x107017eb){ /* 2026-12-22 (iteration 313): symbol allocation (cl = kind; 15 = shared-expression temp, left out): number the pool gives next, callers */
        unsigned* q=(unsigned*)e->ContextRecord->Esp; unsigned kd=e->ContextRecord->Ecx&255,pl; int j,k=0; static const unsigned pool[]={0x1079bc5c,0x1079bc70,0x1079bc68,0x1079bc64,0x1079bc74};
        if(kd!=15){ pl=B(0x1070280d,kd); fprintf(out,"@Y kind %d class %d next ",(int)kd,(int)pl); if(pl<5){ unsigned b=W(pool[pl],0),fr=pl==0?W(0x1079bc60,0):pl==1?W(0x1079bc84,0):0; if(fr)fprintf(out,"%d (reused)",(int)W(fr,0x1c)); else if(!bad(b)&&W(b,4)<W(b,8))fprintf(out,"%d",(int)W(W(b,4),0x1c)); else fprintf(out,"new block"); }
          fprintf(out," from"); for(j=0;j<200&&k<7;j++) if(!IsBadReadPtr(q+j,4)&&q[j]>0x10701000&&q[j]<0x10798400&&B(q[j]-5,0)==0xe8){fprintf(out," %x",q[j]);k++;} fprintf(out,"\n"); } } else if(a==0x10706247){ unsigned y=e->ContextRecord->Ecx; if(!bad(y)&&B(y,4)!=3) fprintf(out,"@Y free %d kind %d\n",(int)W(y,0x1c),B(y,4)); } else if(a==0x10707e6a&&skipn>=0){ int q; if(fnok){ kth++; for(q=0;q<skipn;q++) if(sk[q][0]==kth){ int m; typedef unsigned (__fastcall*NS)(unsigned); for(m=0;m<sk[q][1];m++) ((NS)0x10707ebc)(0x4004); fprintf(out,"@Z skip at %d: %d, first number %d\n",kth,sk[q][1],(int)W(e->ContextRecord->Edi,0x1c)); fflush(out);} } }
      else if(a==0x10707e6a){ /* 2026-12-22 (iteration 313): a new shared-expression temp is created (edi = symbol, ebx = opcode, operand list 0x10799620); callers printed */
        unsigned* q=(unsigned*)e->ContextRecord->Esp; unsigned* l=(unsigned*)0x10799620; int j,k=0; fprintf(out,"@E %d op%x <- ",(int)W(e->ContextRecord->Edi,0x1c),(unsigned)e->ContextRecord->Ebx); for(j=0;j<9&&l[j];j++){opnd(l[j],4);fprintf(out,", ");} fprintf(out," from");
        for(j=0;j<200&&k<7;j++) if(!IsBadReadPtr(q+j,4)&&q[j]>0x10701000&&q[j]<0x10798400&&B(q[j]-5,0)==0xe8){fprintf(out," %x",q[j]);k++;} fprintf(out,"\n"); } else if(a==0x10724985){ /* iteration 302: one reload put on a block edge; ecx = symbol, edx = web (its number is the set index the loop walks in ascending order) */
        fprintf(out,"@L reload {%d/%d^%d} web %d\n",W(e->ContextRecord->Ecx,0x1c),B(e->ContextRecord->Ecx,4),bad(W(e->ContextRecord->Ecx,8))?-1:(int)W(W(e->ContextRecord->Ecx,8),0x1c),W(e->ContextRecord->Edx,0x1c)); }
      else if(a==0x1073c97c){ /* iteration 302: block-local scratch register request; ecx = operand, edx = instruction; free registers and the eax/ecx/edx rotor before the pick */
        unsigned o=e->ContextRecord->Ecx,w=W(o,0x18),r=W(0x1079d710,0),i=e->ContextRecord->Edx; int j; static const char ord[]={1,2,3,7,8,4,6};
        fprintf(out,"@T ask web %x hint %d rotor %d mode %d free:",w,bad(W(w,0x2c))?0:(int)W(W(w,0x2c),0x1c),bad(r)?-1:(int)W(r,0),(int)W(0x107ac0b4,0));
        for(j=0;j<7;j++){ unsigned t=W(0x1079d6ec,4*ord[j]),q=bad(W(0x1079d6c8,4*ord[j]))?0:W(W(0x1079d6c8,4*ord[j]),0),x=W(w,0x1c); int in=0; for(;q&&!IsBadReadPtr((void*)q,12);q=W(q,4)) if(W(q,0)==(x&~31u)&&(W(q,8)>>(x&31)&1))in=1; if(!t&&!in)fprintf(out," %d",ord[j]); }
        { unsigned d=W(i,0x18),g=0; if(!bad(d)&&B(d,8)==1&&!bad(W(d,0x18))&&!bad(W(W(d,0x18),8)))g=W(W(W(d,0x18),8),0x1c); if(W(i,4)==0x12&&!bad(d)&&B(d,8)==5&&!bad(W(d,0x28))&&!W(d,0x20)&&(!W(d,0x2c)||(!(B(d,0x10)&15)&&!W(d,0x24)))){ g=W(W(d,0x28),0x18); g=bad(g)?0:W(g,0x1c); } fprintf(out," op %x line %d dest %d\n",W(i,4),(int)*(unsigned short*)(i+0x10),(int)g); } }
      else if(a==0x1073cc74) fprintf(out,"@T got web %x = %d\n",e->ContextRecord->Edx,(int)e->ContextRecord->Ecx);
      else if(a==0x10732f7c){ /* iteration 310: entry of the register choice: ecx = web, [esp+4] = interference set. One @N2 line per uncoloured neighbour of positive weight that adds to a cost: allowed registers and preferences */
        typedef unsigned (__fastcall*WB)(unsigned); unsigned w=e->ContextRecord->Ecx,q,x,r,p; int b,j,c; static const char ord[]={1,2,3,7,8,4,6}; q=W(W(e->ContextRecord->Esp,4),0);
        for(;q&&!IsBadReadPtr((void*)q,12);q=W(q,4)) for(b=0;b<32;b++) if(W(q,8)>>b&1){ x=((WB)0x107258da)(W(q,0)+b); if(bad(x)||(int)W(x,0x3c)<=0)continue;
          for(c=0,j=0;j<7;j++) for(r=W(W(x,0x20),0);r&&!IsBadReadPtr((void*)r,12);r=W(r,4)) if(W(r,0)==0&&(W(r,8)>>ord[j]&1))c++;
          if(c!=1&&!W(x,0x34))continue;
          fprintf(out,"@N2 of web %d: web %d {%d/%d} prio %d weight %d allowed",W(w,0x1c),W(x,0x1c),bad(W(x,0))?-1:(int)W(W(x,0),0x1c),bad(W(x,0))?-1:B(W(x,0),4),W(x,0xc),W(x,0x3c));
          for(j=0;j<7;j++) for(r=W(W(x,0x20),0);r&&!IsBadReadPtr((void*)r,12);r=W(r,4)) if(W(r,0)==0&&(W(r,8)>>ord[j]&1))fprintf(out," %d",ord[j]);
          for(p=W(x,0x34);p&&!bad(p);p=W(p,0)) fprintf(out," pref %d:%d",(int)W(W(p,4),0x1c),(int)W(p,8)); fprintf(out,"\n"); } }
      else if(a==0x107330fd){ /* iteration 302: register choice. [esp+0x14] = web, edi = the register chosen: priority, weight, allowed registers, cost of each (lowest wins, first of 1 2 3 7 8 4 6 on a tie) */
        static const char ord[]={1,2,3,7,8,4,6}; unsigned w=W(e->ContextRecord->Esp,0x14),y=W(w,0),q; int j,best=0,bc=0;
        fprintf(out,"@C {%d/%d} web %d prio %d second %u weight %d allowed:",bad(y)?-1:(int)W(y,0x1c),bad(y)?-1:B(y,4),W(w,0x1c),W(w,0xc),W(w,0x40),W(w,0x3c));
        for(j=0;j<7;j++){ int in=0; for(q=W(W(w,0x20),0);q&&!IsBadReadPtr((void*)q,12);q=W(q,4)) if(W(q,0)==0&&(W(q,8)>>ord[j]&1))in=1; if(in){ int c=(int)W(0x1079d868,4*ord[j]); fprintf(out," %d:%d",ord[j],c); if(!best||c<bc){best=ord[j];bc=c;} } }
        fprintf(out," predict %d got %d\n",best,(int)e->ContextRecord->Edi); }
      else if(a==0x107237f9||a==0x10724a85){ unsigned w=e->ContextRecord->Ecx,y=W(w,0); fprintf(out,"@L %s {%d/%d} web %d from",a==0x107237f9?"new":"free",bad(y)?-1:(int)W(y,0x1c),bad(y)?-1:B(y,4),W(w,0x1c));
        if(!bad(y)&&B(y,4)==0xd&&!bad(W(y,0x28))){ unsigned o=W(y,0x28),k=B(o,8),t=W(o,0x14); /* 2026-12-22 (iteration 308): constant webs: key of the 64-bucket table 0x1079d750 (10727f41): v value, s symbol number */
          if(k==7) fprintf(out," v%u",W(o,0x18)); else if(!bad(t)){ if(k==3) t=W(W(t,8),0); if(!bad(t)) fprintf(out," s%u",W(t,0x28)); } fprintf(out," from"); }
        { unsigned* q=(unsigned*)e->ContextRecord->Esp; int j,k=0; for(j=0;j<120&&k<5;j++) if(!IsBadReadPtr(q+j,4)&&q[j]>0x10701000&&q[j]<0x10798400&&B(q[j]-5,0)==0xe8){fprintf(out," %x",q[j]);k++;} fprintf(out,"\n"); } } /* web created / returned to the LIFO pool of web numbers */
      else if(a==0x10721785)regions(); else if(a==0x107204d6)split(e->ContextRecord->Ecx,e->ContextRecord->Edx); else if(a==0x10725b42)vfn=e->ContextRecord->Ecx,prio(e->ContextRecord->Ecx,e->ContextRecord->Edx,W(e->ContextRecord->Esp,4)); else if(a==0x1073af90)graph(e->ContextRecord->Ecx); else if(a==0x1073b669)fprintf(out,"@K %x\n",e->ContextRecord->Ecx); else if(a==0x1073b176)ready(e->ContextRecord->Ecx); else if(a==0x1074b617)slots(0); else if(a==0x10733ce3)slots(1); else dump(e->ContextRecord->Ecx,a); wcount++; if(watch){ if(wcount>=wat){ e->ContextRecord->ContextFlags|=0x10010; e->ContextRecord->Dr0=watch; e->ContextRecord->Dr7=0xD0001; } } put(a,saved[i]); pending=i; e->ContextRecord->Eip=a; e->ContextRecord->EFlags|=0x100; return -1; } }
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
