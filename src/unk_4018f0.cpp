// Replay record list (0x4018f0-0x401b00), pointer holder and interpolated mesh set (0x401bb0-0x4021b0).
// 2026-12-14 (iteration 173): RecList 0x4018f0..0x401b00 + vector<void*> dtor 0x401bb0 stay (segment 0x401261..0x401c00, pair 0x401c00); the MeshSet code moved to unk_401c10.cpp.
#include "unk_4018f0.h"
#include "unk_481390.h"
#include <math.h>
#include <vector>
// 2026-12-14: one TU with the old unk_401cf0.cpp (MeshSetLoader::Load 0x401cf0): the original places MeshSet::Interp 0x4021b0 after it
// (0x4018f0..0x401c30, 0x401cf0, 0x4021b0 interleave).
#include <string>
#include <stdexcept>
#include <string.h>
#include "unk_401cf0.h"
#include "debug_log.h"
bool FUN_004a6050(const char* name); /* file exists */

// FUNCTION: RALLYTROPHY 0x4018f0
void RecList::Append(RecNode* n)
{
    if (tail == 0) {
        head = n;
        tail = n;
        n->next = 0;
        return;
    }
    tail->next = n;
    tail = n;
    n->next = 0;
}

// FUNCTION: RALLYTROPHY 0x401920
BOOL RecList::Save(const char* name)
{
    if (count == 0)
        return TRUE;
    RecFile f;
    if (!f.Open(name, 0x82))
        return FALSE;
    BOOL r = WriteTo(&f);
    f.Close();
    return r;
}

// FUNCTION: RALLYTROPHY 0x4019e0
BOOL RecList::WriteTo(RecFile* f)
{
    int magic = 0x42420008;
    f->Write(&magic, 4);
    f->Write(&count, 4);
    f->Write(&extra, 4);
    for (RecNode* n = head; n != 0; n = n->next)
        f->Write(n, 0x5c);
    return TRUE;
}

// FUNCTION: RALLYTROPHY 0x401a40
BOOL RecList::Load(const char* name)
{
    if (!FUN_004a6050(name))
        return FALSE;
    RecFile f;
    if (!f.Open(name, 0x81))
        return FALSE;
    BOOL r = ReadFrom(&f);
    f.Close();
    return r;
}

// FUNCTION: RALLYTROPHY 0x401b00
BOOL RecList::ReadFrom(RecFile* f)
{
    int magic, n, ex;
    f->Read(&magic, 4);
    f->Read(&n, 4);
    f->Read(&ex, 4);
    if (magic == 0x42420008 && n != 0) {
        Stop();
        Reset();
        count = n;
        extra = ex;
        for (; n != 0; n--) {
            RecNode* r = Alloc();
            f->Read(r, 0x5c);
            Append(r);
        }
        return TRUE;
    }
    return FALSE;
}

// FUNCTION: RALLYTROPHY 0x401bb0
// SYMBOL: ??1?$vector@PAXV?$allocator@PAX@std@@@std@@QAE@XZ
// std::vector<T*>::~vector(), out of line; must be the real template instance (callers: stage.h StPtrVecOut,
// unk_40a850_query.h).
// History: analysis/history/unk_4018f0.md
template class std::vector<void*>;
typedef void Generated_401bb0();
