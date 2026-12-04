// Cursor of the ';'-statement reader shared by language.cpp and config.cpp.
// Kept out of rallytrophy.h: FUN_004a2440 and SnowFall::SnowFall flip register
// allocation when that header's declaration count changes (analysis/NOTES.md).
#ifndef STATEMENT_READER_H
#define STATEMENT_READER_H

extern int DAT_00507e7c;          /* read position within the current statement */
extern int DAT_00507e80;          /* length of the current statement */

#endif
