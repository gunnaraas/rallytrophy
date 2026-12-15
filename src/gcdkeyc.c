// GameSpy gcdkeyc.c: CD-key validation client (UDP to key.gamespy.com), compiled as C.
// Third-party SDK code recorded for byte matching; see analysis/range-47c460.md.
#include "gamespy.h"
// 2026-12-14 (iteration 187): current_time is declared before <stdlib.h> brings in rand: MSVC's C front end
// evaluates the operands of `rand() ^ current_time()` in reverse declaration order, so send_auth calls rand first
// like the original (reloccheck consistency finding). nonport.h comes ahead of the system headers.
unsigned int current_time(void);   // nonport.c, 0x480740
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <winsock.h>

void SocketStartUp(void);          // nonport.c, 0x480750
void SocketShutDown(void);         // nonport.c, 0x480770
char* goastrdup(const char* src);  // nonport.c, 0x480780

// Doubly linked list node; the list header is a node whose `next` is the first element.
typedef struct GOAListNode {
    void* data;               // +0x00
    struct GOAListNode* next; // +0x04
    struct GOAListNode* prev; // +0x08
} GOAListNode;

// A pending CD-key check.
enum {
    REQUEST_WAITING = 0,
    REQUEST_AUTHENTICATED = 1,
    REQUEST_REJECTED = 2,
    REQUEST_DONE = 3
};

typedef struct GCDRequest {
    int localId;               // +0x00
    char hash[0x24];           // +0x04: 32-character response hash used as the lookup key
    int sessionKey;            // +0x28
    unsigned int userIp;       // +0x2c
    unsigned int lastSend;     // +0x30: current_time() of the last (re)send
    int tries;                 // +0x34
    int state;                 // +0x38
    void* instance;            // +0x3c
    GCDCallback callback;      // +0x40
    char* errMsg;              // +0x44
    char* sendBuf;             // +0x48: encrypted auth packet kept for resends
    int sendLen;               // +0x4c
} GCDRequest;

// The request a list node carries; gcd_think reads it through the node each time, which is why
// its stores are not scheduled past the later loads.
#define NODE_REQ(node) ((GCDRequest*)(node)->data)

#define REQUEST_TIMEOUT 5000
#define MAX_RETRIES 3

SOCKET sock = INVALID_SOCKET;   // 0x4fe590
int gameId;                     // 0x5643ec
unsigned short localPort;       // 0x5643f4
char enc[8];                    // 0x5643e0: "gamespy", the packet xor key
struct sockaddr_in keyServer;   // 0x5645f8
GOAListNode requests;           // 0x564608
char recvBuf[1024];             // 0x563fe0

void gcd_disconnect_all(void);
void ListInsertTail(GOAListNode* node, GOAListNode* list);
GOAListNode* ListRemove(GOAListNode* node, GOAListNode* list);
void gcd_encrypt(char* buf, int len);
int get_sockaddr(const char* host, unsigned short port, struct sockaddr_in* saddr, struct hostent** savehent);
char* value_for_key(const char* s, const char* key);
GCDRequest* find_request(const char* hash);
void process_uok(const char* buf, int ok);
void process_ison(const char* buf, struct sockaddr* from);
void process_incoming(const char* buf, struct sockaddr* from);
void send_auth(GCDRequest* req, const char* challenge, const char* response);
void send_disc(GCDRequest* req);
void resend_auth(GCDRequest* req);

// FUNCTION: RALLYTROPHY 0x47ef80
void gcd_compute_response(const char* cdKey, const char* challenge, char* response)
{
    char tmp[0x200];
    char randstr[12];
    unsigned int random;

    if (strlen(cdKey) * 2 + strlen(challenge) + 8 >= sizeof(tmp)) {
        strcpy(response, "a");
        return;
    }
    srand(time(0) ^ 0x33333333);
    random = (rand() << 16) | rand();
    sprintf(randstr, "%.8x", random);
    sprintf(tmp, "%s%d%s", cdKey, random % 0xffff, challenge);
    MD5Digest((const unsigned char*)cdKey, strlen(cdKey), response);
    strcpy(response + 0x20, randstr);
    MD5Digest((const unsigned char*)tmp, strlen(tmp), response + 0x28);
}

// FUNCTION: RALLYTROPHY 0x47f090
int gcd_init(int gameid)
{
    struct sockaddr_in saddr;
    int saddrlen;

    SocketStartUp();
    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET)
        return -1;
    get_sockaddr(0, 0, &saddr, 0);
    if (bind(sock, (struct sockaddr*)&saddr, sizeof(saddr)) == SOCKET_ERROR)
        return -1;
    saddrlen = sizeof(saddr);
    if (getsockname(sock, (struct sockaddr*)&saddr, &saddrlen) == SOCKET_ERROR)
        return -1;
    localPort = saddr.sin_port;
    get_sockaddr("key.gamespy.com", 29910, &keyServer, 0);
    gameId = gameid;
    requests.next = 0;
    requests.prev = 0;
    requests.data = 0;
    srand(current_time());
    enc[7] = 0;
    enc[0] = 'g';
    enc[1] = 'a';
    enc[2] = 'm';
    enc[3] = 'e';
    enc[4] = 's';
    enc[5] = 'p';
    enc[6] = 'y';
    return 0;
}

// FUNCTION: RALLYTROPHY 0x47f1a0
void gcd_shutdown(void)
{
    gcd_disconnect_all();
    closesocket(sock);
    sock = INVALID_SOCKET;
    SocketShutDown();
}

// FUNCTION: RALLYTROPHY 0x47f1c0
void gcd_authenticate_user(int localId, unsigned int userIp, const char* challenge, const char* response,
                           GCDCallback callback, void* instance)
{
    char* errmsg = 0;
    char hash[0x21];
    int matches = 0;
    GOAListNode* node;
    GCDRequest* req;

    strncpy(hash, response, 0x20);
    hash[0x20] = 0;
    if (strlen(response) < 0x48)
        errmsg = goastrdup("a");
    for (node = requests.next; node; node = node->next) {
        if (strcmp(hash, ((GCDRequest*)node->data)->hash) == 0)
            matches++;
    }
    if (matches > 1)
        errmsg = goastrdup("a");
    req = (GCDRequest*)malloc(sizeof(GCDRequest));
    req->localId = localId;
    req->userIp = userIp;
    req->instance = instance;
    req->callback = callback;
    req->errMsg = 0;
    req->sendBuf = 0;
    strcpy(req->hash, hash);
    node = (GOAListNode*)malloc(sizeof(GOAListNode));
    node->data = req;
    ListInsertTail(node, &requests);
    if (errmsg) {
        req->state = REQUEST_REJECTED;
        req->errMsg = errmsg;
        return;
    }
    send_auth(req, challenge, response);
}

// FUNCTION: RALLYTROPHY 0x47f300
void gcd_disconnect_user(int localId)
{
    GOAListNode* node;
    GCDRequest* req;

    for (node = requests.next; node; node = node->next) {
        if (((GCDRequest*)node->data)->localId == localId) {
            send_disc((GCDRequest*)node->data);
            ListRemove(node, &requests);
            req = (GCDRequest*)node->data;
            if (req->sendBuf)
                free(req->sendBuf);
            free(req);
            free(node);
            return;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x47f360
void gcd_disconnect_all(void)
{
    GOAListNode* node;
    GCDRequest* req;

    while ((node = requests.next) != 0) {
        send_disc((GCDRequest*)node->data);
        ListRemove(node, &requests);
        req = (GCDRequest*)node->data;
        if (req->sendBuf)
            free(req->sendBuf);
        free(req);
        free(node);
    }
}

// FUNCTION: RALLYTROPHY 0x47f3b0
// Was: NONMATCHING: only the scheduling of one store differed: the original writes req->state = DONE before loading req->sendBuf.
// 2026-12-03: local for sendBuf, if/else callback split, comma-free assignment order, volatile-free reorders: all 11 or worse.
// 2026-12-04: exact by reading the request through node->data (as gcd_disconnect_user does) instead of a cached
//   req local; with a separate pointer expression the compiler no longer sinks the state store past the sendBuf load.
void gcd_think(void)
{
    int fromlen;
    struct timeval timeout;
    struct sockaddr_in from;
    fd_set set;
    GOAListNode* node;
    GOAListNode* removed;
    GCDRequest* req;
    int len, ready;
    const char* msg;
    const char* text;

    fromlen = sizeof(from);
    timeout.tv_sec = 0;
    timeout.tv_usec = 0;
    set.fd_array[0] = sock;
    set.fd_count = 1;
    while (1) {
        ready = select(FD_SETSIZE, &set, 0, 0, &timeout);
        if (ready == SOCKET_ERROR || ready == 0)
            break;
        len = recvfrom(sock, recvBuf, sizeof(recvBuf) - 1, 0, (struct sockaddr*)&from, &fromlen);
        if (len != SOCKET_ERROR) {
            recvBuf[len] = 0;
            gcd_encrypt(recvBuf, len);
            process_incoming(recvBuf, (struct sockaddr*)&from);
        }
    }

    for (node = requests.next; node; node = node->next) {
        switch (NODE_REQ(node)->state) {
        case REQUEST_REJECTED:
            removed = node;
            node = node->prev;
            ListRemove(removed, &requests);
            req = (GCDRequest*)removed->data;
            msg = req->errMsg;
            text = "";
            if (msg)
                text = msg;
            req->callback(req->localId, 0, text, req->instance);
            free(req->sendBuf);
            if (msg)
                free(req->errMsg);
            free(req);
            free(removed);
            break;
        case REQUEST_WAITING:
            if (current_time() < NODE_REQ(node)->lastSend + REQUEST_TIMEOUT)
                break;
            if (NODE_REQ(node)->tries <= MAX_RETRIES) {
                resend_auth(NODE_REQ(node));
                break;
            }
            // out of retries: report like a validation, the game lets the player in
        case REQUEST_AUTHENTICATED:
            msg = (NODE_REQ(node)->state == REQUEST_AUTHENTICATED) ? "Validated" : "Validation Timeout";
            NODE_REQ(node)->callback(NODE_REQ(node)->localId, 1, msg, NODE_REQ(node)->instance);
            NODE_REQ(node)->state = REQUEST_DONE;
            free(NODE_REQ(node)->sendBuf);
            NODE_REQ(node)->sendBuf = 0;
            break;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x47f540
void process_incoming(const char* buf, struct sockaddr* from)
{
    char cmd[0x20];
    const char* end;
    int len;

    cmd[0] = 0;
    if (buf[0] != '\\')
        return;
    end = strchr(buf + 1, '\\');
    len = end - buf;
    if (len <= 0x20) {
        strncpy(cmd, buf + 1, len - 1);
        cmd[len - 1] = 0;
    }
    if (!cmd[0])
        return;
    if (strcmp(cmd, "uok") == 0)
        process_uok(buf, 1);
    else if (strcmp(cmd, "unok") == 0)
        process_uok(buf, 0);
    else if (strcmp(cmd, "ison") == 0)
        process_ison(buf, from);
}

// FUNCTION: RALLYTROPHY 0x47f670
void process_uok(const char* buf, int ok)
{
    char hash[0x21];
    int sessionKey;
    GCDRequest* req;

    sessionKey = atoi(value_for_key(buf, "skey"));
    strncpy(hash, value_for_key(buf, "cd"), 0x20);
    hash[0x20] = 0;
    req = find_request(hash);
    if (req && req->sessionKey == sessionKey && req->state != REQUEST_DONE) {
        if (ok) {
            req->state = REQUEST_AUTHENTICATED;
        } else {
            req->state = REQUEST_REJECTED;
            req->errMsg = goastrdup(value_for_key(buf, "errmsg"));
        }
    }
}

// FUNCTION: RALLYTROPHY 0x47f710
GCDRequest* find_request(const char* hash)
{
    GOAListNode* node;

    for (node = requests.next; node; node = node->next) {
        if (strcmp(hash, ((GCDRequest*)node->data)->hash) == 0)
            return (GCDRequest*)node->data;
    }
    return NULL;
}

// FUNCTION: RALLYTROPHY 0x47f770
void process_ison(const char* buf, struct sockaddr* from)
{
    char reply[0x40];
    int sessionKey, len;
    GCDRequest* req;

    sessionKey = atoi(value_for_key(buf, "skey"));
    req = find_request(value_for_key(buf, "cd"));
    if (req && req->state == REQUEST_DONE)
        len = sprintf(reply, "\\uon\\\\skey\\%d", sessionKey);
    else
        len = sprintf(reply, "\\uoff\\\\skey\\%d", sessionKey);
    gcd_encrypt(reply, len);
    sendto(sock, reply, len, 0, from, sizeof(*from));
}

// FUNCTION: RALLYTROPHY 0x47f800
void send_disc(GCDRequest* req)
{
    char buf[0x200];
    int len;

    len = sprintf(buf, "\\disc\\\\pid\\%d\\cd\\%s\\ip\\%d", gameId, req->hash, req->userIp);
    gcd_encrypt(buf, len);
    sendto(sock, buf, len, 0, (struct sockaddr*)&keyServer, sizeof(keyServer));
}

// FUNCTION: RALLYTROPHY 0x47f860
void send_auth(GCDRequest* req, const char* challenge, const char* response)
{
    char buf[0x200];
    int len;

    req->state = REQUEST_WAITING;
    req->sessionKey = (rand() ^ current_time()) & 0x3fff;
    req->lastSend = current_time();
    req->tries = 1;
    len = sprintf(buf, "\\auth\\\\pid\\%d\\ch\\%s\\resp\\%s\\ip\\%d\\skey\\%d", gameId, challenge, response,
                  req->userIp, req->sessionKey);
    gcd_encrypt(buf, len);
    sendto(sock, buf, len, 0, (struct sockaddr*)&keyServer, sizeof(keyServer));
    req->sendBuf = (char*)malloc(len);
    memmove(req->sendBuf, buf, len);
    req->sendLen = len;
}

// FUNCTION: RALLYTROPHY 0x47f920
void resend_auth(GCDRequest* req)
{
    req->lastSend = current_time();
    req->tries++;
    sendto(sock, req->sendBuf, req->sendLen, 0, (struct sockaddr*)&keyServer, sizeof(keyServer));
}

int valueIndex;        // 0x5643f0
char value[2][256];    // 0x5643f8

// FUNCTION: RALLYTROPHY 0x47f960
char* value_for_key(const char* s, const char* key)
{
    char keyspec[256] = "\\";
    char* pos;
    char* valuePtr;

    valueIndex ^= 1;
    strcat(keyspec, key);
    strcat(keyspec, "\\");
    pos = strstr(s, keyspec);
    if (!pos)
        return "";
    pos += strlen(keyspec);
    valuePtr = value[valueIndex];
    while (*pos && *pos != '\\')
        *valuePtr++ = *pos++;
    *valuePtr = 0;
    return value[valueIndex];
}

// FUNCTION: RALLYTROPHY 0x47fa60
void gcd_encrypt(char* buf, int len)
{
    char* key = enc;
    int i;

    for (i = 0; i < len; i++) {
        buf[i] ^= *key++;
        if (!*key)
            key = enc;
    }
}

// FUNCTION: RALLYTROPHY 0x47faa0
// Was: NONMATCHING. The original re-reads the saddr argument from the stack for *result instead of reusing the register copy (21 bytes).
// 2026-12-03: found/else-branch/hent-ternary/early-return forms give 173 bytes (else path uses edi, not the stack arg); none reload saddr.
// 2026-12-04: exact with the public GameSpy SDK form: hent is left uninitialised when the address parses, so *savehent
// gets whatever its stack home holds; VC6 gives hent the dead saddr argument slot, hence the "reload" of saddr.
int get_sockaddr(const char* host, unsigned short port, struct sockaddr_in* saddr, struct hostent** savehent)
{
    struct hostent* hent;

    memset(saddr, 0, sizeof(*saddr));
    saddr->sin_family = AF_INET;
    saddr->sin_port = htons(port);
    if (!host)
        saddr->sin_addr.s_addr = 0;
    else
        saddr->sin_addr.s_addr = inet_addr(host);
    if (saddr->sin_addr.s_addr == INADDR_NONE && strcmp(host, "255.255.255.255") != 0) {
        hent = gethostbyname(host);
        if (!hent)
            return 0;
        saddr->sin_addr.s_addr = *(unsigned long*)hent->h_addr;
    }
    if (savehent)
        *savehent = hent; // SDK bug kept: hent is uninitialised on the numeric-address path (no caller passes savehent)
    return 1;
}

// FUNCTION: RALLYTROPHY 0x47fb50
void ListInsertTail(GOAListNode* node, GOAListNode* list)
{
    while (list->next)
        list = list->next;
    list->next = node;
    node->prev = list;
    node->next = 0;
}

// FUNCTION: RALLYTROPHY 0x47fb80
GOAListNode* ListRemove(GOAListNode* node, GOAListNode* list)
{
    GOAListNode* next;
    GOAListNode* prev;

    if (!node) {
        node = list->next;
        if (!node)
            return node;
    }
    next = node->next;
    prev = node->prev;
    prev->next = next;
    if (next)
        next->prev = prev;
    return node;
}
