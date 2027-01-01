#ifndef DEBUG_LOG_H
#define DEBUG_LOG_H
// The printf-style debug logger of the game (0x470cf0 in the 1.00 build). The 1.01 release build compiles every call
// out; the dead statements must stay for the match, as must the `if (1) {} else` form and extern "C".
// History: analysis/history/headers.md
extern "C" void DebugLog(const char* format, ...);
#define DEBUG_LOG if (1) {} else DebugLog
#endif
