/* The file cipher (0x4010f0 / 0x401180): XXTEA over dwords, an empty class.
 * 2026-12-24 (iteration 336): one declaration for the three copies (Cipher_ in src/unk_4010f0.cpp, FB3_Cipher in src/unk_44d260.cpp, Cipher in
 * src/unk_48fe20.cpp). Previous lines: commit f36ec135. Include after windows.h (DWORD). */
#ifndef FILE_CIPHER_H
#define FILE_CIPHER_H
class Cipher {
public:
    Cipher() {}
    ~Cipher() {}
    void Encrypt(DWORD* data, DWORD* key, DWORD count);   // 0x4010f0
    void Decrypt(DWORD* data, DWORD* key, DWORD count);   // 0x401180
};
#endif
