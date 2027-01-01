#ifndef RT_FSTREAM_H
#define RT_FSTREAM_H
// The game links the multithreaded runtime: its ios carries a lock, which makes fstream 100 bytes instead of 72.
// Include <fstream.h> through here, never directly.
#define _MT
#include <fstream.h>
#undef _MT
#endif
