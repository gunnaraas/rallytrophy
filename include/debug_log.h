#ifndef DEBUG_LOG_H
#define DEBUG_LOG_H
// The game's printf-style debug logger (0x470cf0 in the 1.00 build). The 1.01 release build compiles every call out,
// but the dead statements still count in VC6's inlining decisions, so they are kept where 1.00 shows them
// (tools/v100log.py lists the sites and format strings). The macro spelling is a guess: `if (1) {} else` matched
// LoadSample where `1 ? (void)0 :` and `if (0)` did not.
// extern "C": VC6 takes such a function as one that does not throw. Stage::AddSplit shows that the release build's statement has that property: the
// calls give the function an exception frame in 1.00, and 1.01 has none (as a C++ function 641 bytes differ).
extern "C" void DebugLog(const char* format, ...);
#define DEBUG_LOG if (1) {} else DebugLog
#endif
