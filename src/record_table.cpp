// Highscore tables (0x48fe20-0x49094f): class RecordTable, embedded in the game object at +0x5c30.
// Records are ScoreRecord (0x60 bytes); a list holds the ten best of one car (0 all cars, 1..22 the car model).
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include <string.h>
#include <windows.h>

int g_recordVersion20010823 = 0x20010823;   // 0x4ff344
int g_recordVersion20011129 = 0x20011129;   // 0x4ff348
int g_recordVersion20020111 = 0x20020111;   // 0x4ff34c
int g_recordVersion = 0x20020122;   // 0x4ff350
int g_nationalityRemap[32] = {   // 0x4ff354: nationality remap for the older file versions
    0, 1, 2, 3, 4, 5, 7, 13,
    9, 14, 17, 19, 20, 21, 61, 22,
    28, 26, 30, 37, 39, 41, 42, 45,
    49, 51, 52, 53, 54, 55, 58, 62,
};
DWORD g_recordCipherKey[4] = {0x87fa658f, 0xae89b2c4, 0x7ab568e1, 0x1871a5a};           // cipher key [0x4ff3d4]

// The file cipher (XXTEA over dwords); an empty class in the original (this is unused).
#include "file_cipher.h"

// FUNCTION: RALLYTROPHY 0x48fe20
RecordTable::RecordTable()
{
    dirty = 0;
    SetDefaults();
}

// FUNCTION: RALLYTROPHY 0x48fe40
// Fills the tables with 36 s per split, 6 minutes per stage and lap, and one hour in the three rally lists.
// History: analysis/history/record_table.md
void RecordTable::SetDefaults()
{
    SYSTEMTIME now;
    GetSystemTime(&now);
    for (int g = 0; g < 5; g++) {
        int count = 11;
        int base;
        if (!g) {
            count = 13;
            base = 0;
        } else {
            base = g * 11 + 2;
        }
        for (int h = 0; h < count; h++) {
            for (int k = 0; k < 23; k++) {
                int car = k;
                if (!k) {
                    car = 1;
                }
                for (int e = 0; e < 10; e++) {
                    ScoreRecord* record = (ScoreRecord*)records + ((base + h) * 23 + k) * 10 + e;
                    memset(record, 0, sizeof(ScoreRecord));
                    strcpy(record->name, "");
                    record->nationality = 0;
                    record->carModel = car;
                    record->date = now;
                    int t = 0x8ca0;
                    int* split = record->splits;
                    for (; t < 0x60ae0; t += 0x8ca0) {
                        *split++ = t;
                    }
                    record->time = 0x57e40;
                    if (h < 3) {
                        record->time = 0x36ee80;
                    }
                    record->maxSpeed = 0.0f;
                }
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x48ffd0
// The record of a stage: rally a, stage b, rank c, car d (0 all cars), counted from 0. Skips the three lists of rally totals.
RecordEntry* RecordTable::GetRecordSkip3(int a, int b, int c, int d)
{
    int group = a;
    if (group) {
        group = group * 11 + 2;
    }
    return (RecordEntry*)(records + (((group + b + 3) * 23 + d) * 10 + c) * 0x60);
}

// FUNCTION: RALLYTROPHY 0x490010
// The record at rank c for car d; a and b give the list without skipping the lists of rally totals.
RecordEntry* RecordTable::GetRecord(int a, int b, int c, int d)
{
    int group = a;
    if (group) {
        group = group * 11 + 2;
    }
    return (RecordEntry*)(records + (((group + b) * 23 + d) * 10 + c) * 0x60);
}

// The record at (list, car, rank), written out at every use as the inlined accessor 0x490010 leaves it.
#define RT_REC(list, car, i) ((ScoreRecord*)records + (((list) * 23 + (car)) * 10 + (i)))

// FUNCTION: RALLYTROPHY 0x490050
// Inserts by finish time (splits[9]) into the list of all cars and the list of the car. Returns 1 for a new best of all cars.
// Every record access is the plain indexed expression RT_REC (no first/p/key locals); VC6 does its own CSE.
// History: analysis/history/record_table.md
int RecordTable::InsertStageRecord(ScoreRecord* record, int a, int b)
{
    int result = 0;
    int list = !a ? 0 : a * 11 + 2;
    list += b + 3;
    for (int i = 0; i < 10; i++) {
        if (record->splits[9] < RT_REC(list, 0, i)->splits[9]) {
            dirty = 1;
            if (!i) result = 1;
            for (int j = 9; j > i; j--) *RT_REC(list, 0, j) = *RT_REC(list, 0, j - 1);
            *RT_REC(list, 0, i) = *record;
            break;
        }
    }
    int car = record->carModel;
    for (int k = 0; k < 10; k++) {
        if (record->splits[9] < RT_REC(list, car, k)->splits[9]) {
            dirty = 1;
            for (int j = 9; j > k; j--) *RT_REC(list, car, j) = *RT_REC(list, car, j - 1);
            *RT_REC(list, car, k) = *record;
            break;
        }
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x4901b0
// Inserts by lap time (`time`).
// Every record access is the plain indexed expression RT_REC (no first/p/key locals); VC6 does its own CSE.
// History: analysis/history/record_table.md
int RecordTable::InsertLapRecord(ScoreRecord* record, int a, int b)
{
    int result = 0;
    int list = !a ? 0 : a * 11 + 2;
    list += b + 3;
    for (int i = 0; i < 10; i++) {
        if (record->time < RT_REC(list, 0, i)->time) {
            dirty = 1;
            if (!i) result = 1;
            for (int j = 9; j > i; j--) *RT_REC(list, 0, j) = *RT_REC(list, 0, j - 1);
            *RT_REC(list, 0, i) = *record;
            break;
        }
    }
    int car = record->carModel;
    for (int k = 0; k < 10; k++) {
        if (record->time < RT_REC(list, car, k)->time) {
            dirty = 1;
            for (int j = 9; j > k; j--) *RT_REC(list, car, j) = *RT_REC(list, car, j - 1);
            *RT_REC(list, car, k) = *record;
            break;
        }
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x490310
// Inserts a rally total by `time`; b is the difficulty (0..2). The lists stand in front of those of the stages.
// Every record access is the plain indexed expression RT_REC (no first/p/key locals); VC6 does its own CSE.
// History: analysis/history/record_table.md
int RecordTable::InsertRallyRecord(ScoreRecord* record, int a, int b)
{
    int result = 0;
    int list = (!a ? 0 : a * 11 + 2) + b;
    for (int i = 0; i < 10; i++) {
        if (record->time < RT_REC(list, 0, i)->time) {
            dirty = 1;
            if (!i) result = 1;
            for (int j = 9; j > i; j--) *RT_REC(list, 0, j) = *RT_REC(list, 0, j - 1);
            *RT_REC(list, 0, i) = *record;
            break;
        }
    }
    int car = record->carModel;
    for (int k = 0; k < 10; k++) {
        if (record->time < RT_REC(list, car, k)->time) {
            dirty = 1;
            for (int j = 9; j > k; j--) *RT_REC(list, car, j) = *RT_REC(list, car, j - 1);
            *RT_REC(list, car, k) = *record;
            break;
        }
    }
    return result;
}


// The record of the oldest file version (0x68 bytes).
// 0x20 is the nationality in the old numbering (g_nationalityRemap).
struct OldScoreRecord {
    char name[0x1e];                   // 0x00
    int nationality;                   // 0x20: index into g_nationalityRemap
    char carModel;                     // 0x24: car model
    char pad25[3];
    SYSTEMTIME date;                   // 0x28
    int splits[10];                    // 0x38
    int time;                          // 0x60
    int unk64;
};

// FUNCTION: RALLYTROPHY 0x490470
// Loads the highscore file: the current format is the whole table, enciphered; the older formats are converted.
// A file of version 20020111 is not read: the defaults stay.
// RT_REC(base + h, k, e) is written out at each use (no cached locals); the rank is read into an int first:
// `int n = counts[c]; *RT_REC(.., c + 1, n) = record; counts[c]++;` (picks esi for the slot reload).
// History: analysis/history/record_table.md
void RecordTable::LoadRecords(const char* file)
{
    if (!File::Exists(file)) {
        dirty = 1;
        return;
    }
    File stream;
    stream.Open(file, 0x81);
    int magic;
    stream.Read(&magic, 4);
    if (magic == g_recordVersion) {
        stream.Read(this, 0x133440);
        Cipher cipher;
        cipher.Decrypt((DWORD*)this, g_recordCipherKey, 0x4cd10);
    } else if (magic == g_recordVersion20020111) {
        dirty = 1;
    } else if (magic == g_recordVersion20011129) {
        dirty = 1;
        for (int g = 0; g < 5; g++) {
            int base = !g ? 0 : g * 11 + 2;
            for (int h = 0; h < 13; h++) {
                for (int k = 0; k < 23; k++) {
                    for (int e = 0; e < 10; e++) {
                        if (g > 0 && h > 10) {
                            ScoreRecord skipped;
                            stream.Read(&skipped, 0x60);
                        } else {
                            stream.Read(RT_REC(base + h, k, e), 0x60);
                            RT_REC(base + h, k, e)->nationality = g_nationalityRemap[(char)RT_REC(base + h, k, e)->nationality];
                        }
                    }
                }
            }
        }
    } else if (magic == g_recordVersion20010823) {
        dirty = 1;
        for (int g = 0; g < 5; g++) {
            int base = !g ? 0 : g * 11 + 2;
            for (int h = 0; h < 10; h++) {
                unsigned char counts[22];
                memset(counts, 0, sizeof counts);
                for (int e = 0; e < 10; e++) {
                    OldScoreRecord old;
                    stream.Read(&old, 0x68);
                    if (g == 0 || h < 8) {
                        ScoreRecord record;
                        memcpy(record.name, old.name, 0x1e);
                        record.nationality = g_nationalityRemap[old.nationality];
                        record.carModel = old.carModel;
                        record.date = old.date;
                        memcpy(record.splits, old.splits, sizeof(old.splits));
                        record.time = old.time;
                        record.maxSpeed = 0.0f;
                        *RT_REC(base + h + 3, 0, e) = record;
                        int c = record.carModel - 1;
                        int n = counts[c];
                        *RT_REC(base + h + 3, c + 1, n) = record;
                        counts[c]++;
                    }
                }
            }
        }
    }
    stream.Close();
}

// FUNCTION: RALLYTROPHY 0x490820
// Saves the table (when dirty) as the current file version, enciphered.
void RecordTable::Save(const char* file)
{
    if (dirty) {
        File stream;
        stream.Open(file, 0x82);
        stream.Write(&g_recordVersion, 4);
        BYTE* copy = new BYTE[0x133440];
        memcpy(copy, this, 0x133440);
        Cipher cipher;
        cipher.Encrypt((DWORD*)copy, g_recordCipherKey, 0x4cd10);
        stream.Write(copy, 0x133440);
        delete copy;
        stream.Close();
        dirty = 0;
    }
}

// Module end: the guard-bit initialiser of the STL header statics and its
// atexit registration, which VC6 emits for every file including <string>/<vector>.

// FUNCTION: RALLYTROPHY 0x490920
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x490940
// SYMBOL: _$E22

// Empty or one-line members the linker folded with an identical function of another class.
RecordTable::~RecordTable() {}
