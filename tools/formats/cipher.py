"""The cipher of relay.sav and the high-score file: XXTEA variant, class Cipher (Encrypt 0x4010f0, Decrypt 0x401180).
Unlike the published XXTEA, a word is mixed with its left neighbour only."""
import array

DELTA, MASK = 0x9E3779B9, 0xFFFFFFFF


def _words(data):
    w = array.array("I", data)
    if w.itemsize != 4:
        raise RuntimeError("array 'I' is not 4 bytes here")
    return w


def _bytes(words):
    return words.tobytes()


def encrypt(data, key):
    w = _words(data)
    n = len(w)
    total, z = 0, w[n - 1]
    for _ in range(0x34 // n + 6):
        total = total + DELTA & MASK
        k = [key[i ^ (total >> 2 & 3)] + total & MASK for i in range(4)]
        for i in range(n):
            z = w[i] = w[i] + (((z >> 5 ^ z << 4) + z & MASK) ^ k[i & 3]) & MASK
    return _bytes(w)


def decrypt(data, key):
    w = _words(data)
    n = len(w)
    total = (0x34 // n + 6) * DELTA & MASK
    while total:
        k = [key[i ^ (total >> 2 & 3)] + total & MASK for i in range(4)]
        for i in range(n - 1, -1, -1):
            y = w[i - 1]                    # i = 0 takes the last word
            w[i] = w[i] - (((y >> 5 ^ y << 4) + y & MASK) ^ k[i & 3]) & MASK
        total = total - DELTA & MASK
    return _bytes(w)
