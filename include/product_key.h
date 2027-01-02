// The product key (winmain.cpp).
#ifndef PRODUCT_KEY_H
#define PRODUCT_KEY_H

extern unsigned char g_productKeyBlob[20]; // 0x56b0d8: the stored product key (4 x {xor byte, 4 data bytes})
const char* GetProductKey(void);

#endif
