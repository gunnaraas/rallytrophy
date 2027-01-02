// Race times as text (src/net_race.cpp).
#ifndef TIME_FORMAT_H
#define TIME_FORMAT_H

void FormatTime(int time, char* text);      // 0x4821d0: "MM:SS:hh"
void FormatTimeDelta(int time, char* text); // 0x4822b0: "+M:SS:hh", leading zeros dropped

#endif
