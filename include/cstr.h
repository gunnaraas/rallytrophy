// CStr: a heap string held by one char* (0x4bc8b0..0x4bc930, src/unk_4bc8b0.cpp).
#ifndef CSTR_H
#define CSTR_H
class CStr {
public:
    CStr();                        // 0x40c6f0 (shared with other one-pointer constructors)
    ~CStr();                       // 0x4bc8b0
    void Set(const char* s);       // 0x4bc8c0
    const char* Get();             // 0x4bc930
    char* p;
};
#endif
