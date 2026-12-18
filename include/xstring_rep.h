// 2026-12-17 (iteration 261): the shared part of the std::string stand-ins: VC6 <xstring>'s basic_string<char> data
// (allocator, _Ptr, _Len, _Res) with its _Refcnt and _Tidy, so a stand-in's destructor is xstring's own
// `~basic_string() {_Tidy(true); }` (`~X() { TidyIn(true); }`), not the real destructor called through a cast to
// std::string: that cast call is one inline level more and flips the ptr/len loads of expanded appends (NOTES
// iteration 260, Stage::LoadSoundFiles). Stand-ins keep their own out-of-line members (Tidy 0x402700, Assign ...).
#ifndef XSTRING_REP_H
#define XSTRING_REP_H
#include <string>
struct XStringRep {
    XStringRep(const std::allocator<char>& a) : alloc(a) {}
    unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }   // xstring's _Refcnt
    void TidyIn(bool built)                                              // xstring's _Tidy, expanded
    {
        if (!built || ptr == 0)
            ;
        else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255)
            alloc.deallocate(ptr - 1, res + 2);
        else
            --Refcnt(ptr);
        ptr = 0, len = 0, res = 0;
    }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};
#endif
