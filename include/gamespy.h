// GameSpy SDK pieces linked into the game: the CD-key client (gcdkeyc.c), MD5 (md5c.c) and nonport.c helpers.
#ifndef GAMESPY_H
#define GAMESPY_H

// gcdkeyc.c: CD-key validation against key.gamespy.com. A request is queued by gcd_authenticate_user and
// resolved by gcd_think, which calls back once the master has answered or the retries ran out.
#ifdef __cplusplus
extern "C" {
#endif

typedef void (*GCDCallback)(int localId, int authenticated, const char* errMsg, void* instance);

int gcd_init(int gameId);
void gcd_shutdown(void);
void gcd_authenticate_user(int localId, unsigned int userIp, const char* challenge, const char* response,
                           GCDCallback callback, void* instance);
void gcd_disconnect_user(int localId);
void gcd_think(void);
void gcd_compute_response(const char* cdKey, const char* challenge, char* response);

// md5c.c
typedef struct MD5_CTX {
    unsigned int state[4];    // +0x00
    unsigned int count[2];    // +0x10: bit count
    unsigned char buffer[64]; // +0x18
} MD5_CTX;

void MD5Init(MD5_CTX* context);
void MD5Update(MD5_CTX* context, const unsigned char* input, unsigned int inputLen);
void MD5Final(unsigned char digest[16], MD5_CTX* context);
void MD5Digest(const unsigned char* input, unsigned int length, char* output);

#ifdef __cplusplus
}
#endif

#endif
