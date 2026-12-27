/* The file cipher (0x4010f0 / 0x401180): XXTEA over dwords, an empty class. Include after windows.h (DWORD). */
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
