// GameSpy md5c.c: RFC 1321 MD5 (RSA reference implementation), compiled as C.
#include "gamespy.h"
#include <stdio.h>
#include <string.h>

typedef unsigned int UINT4;

void FUN_0047fd00(UINT4 state[4], const unsigned char block[64]); // MD5Transform (md5_transform.c)

static unsigned char PADDING[64] = { 0x80 };

void MD5_memcpy(void* output, const void* input, unsigned int len);
void MD5_memset(void* output, int value, unsigned int len);
void Encode(unsigned char* output, const UINT4* input, unsigned int len);
void Decode(UINT4* output, const unsigned char* input, unsigned int len);
void MD5DigestToHex(const unsigned char* digest, char* output);


// FUNCTION: RALLYTROPHY 0x47fbb0
void MD5Init(MD5_CTX* context)
{
    context->count[0] = context->count[1] = 0;
    context->state[0] = 0x67452301;
    context->state[1] = 0xefcdab89;
    context->state[2] = 0x98badcfe;
    context->state[3] = 0x10325476;
}

// FUNCTION: RALLYTROPHY 0x47fbe0
void MD5Update(MD5_CTX* context, const unsigned char* input, unsigned int inputLen)
{
    unsigned int i, index, partLen;

    index = (unsigned int)((context->count[0] >> 3) & 0x3F);
    if ((context->count[0] += ((UINT4)inputLen << 3)) < ((UINT4)inputLen << 3))
        context->count[1]++;
    context->count[1] += ((UINT4)inputLen >> 29);
    partLen = 64 - index;
    if (inputLen >= partLen) {
        MD5_memcpy(&context->buffer[index], input, partLen);
        FUN_0047fd00(context->state, context->buffer);
        for (i = partLen; i + 63 < inputLen; i += 64)
            FUN_0047fd00(context->state, &input[i]);
        index = 0;
    } else
        i = 0;
    MD5_memcpy(&context->buffer[index], &input[i], inputLen - i);
}

// FUNCTION: RALLYTROPHY 0x47fc90
void MD5Final(unsigned char digest[16], MD5_CTX* context)
{
    unsigned char bits[8];
    unsigned int index, padLen;

    Encode(bits, context->count, 8);
    index = (unsigned int)((context->count[0] >> 3) & 0x3f);
    padLen = (index < 56) ? (56 - index) : (120 - index);
    MD5Update(context, PADDING, padLen);
    MD5Update(context, bits, 8);
    Encode(digest, context->state, 16);
    MD5_memset(context, 0, sizeof(*context));
}

// FUNCTION: RALLYTROPHY 0x4805d0
void Encode(unsigned char* output, const UINT4* input, unsigned int len)
{
    unsigned int i, j;
    for (i = 0, j = 0; j < len; i++, j += 4) {
        output[j] = (unsigned char)(input[i] & 0xff);
        output[j + 1] = (unsigned char)((input[i] >> 8) & 0xff);
        output[j + 2] = (unsigned char)((input[i] >> 16) & 0xff);
        output[j + 3] = (unsigned char)((input[i] >> 24) & 0xff);
    }
}

// FUNCTION: RALLYTROPHY 0x480620
void Decode(UINT4* output, const unsigned char* input, unsigned int len)
{
    unsigned int i, j;
    for (i = 0, j = 0; j < len; i++, j += 4)
        output[i] = ((UINT4)input[j]) | (((UINT4)input[j + 1]) << 8) | (((UINT4)input[j + 2]) << 16) | (((UINT4)input[j + 3]) << 24);
}

// FUNCTION: RALLYTROPHY 0x480670
void MD5_memcpy(void* output, const void* input, unsigned int len)
{
    memcpy(output, input, len);
}

// FUNCTION: RALLYTROPHY 0x480690
void MD5_memset(void* output, int value, unsigned int len)
{
    memset(output, value, len);
}

// FUNCTION: RALLYTROPHY 0x4806c0
void MD5DigestToHex(const unsigned char* digest, char* output)
{
    unsigned int i;
    for (i = 0; i < 16; i++)
        sprintf(output + i * 2, "%02x", digest[i]);
}

// FUNCTION: RALLYTROPHY 0x4806f0
void MD5Digest(const unsigned char* input, unsigned int length, char* output)
{
    MD5_CTX context;
    unsigned char digest[16];
    MD5Init(&context);
    MD5Update(&context, input, length);
    MD5Final(digest, &context);
    MD5DigestToHex(digest, output);
}
