// 2026-12-14 (iteration 173): this file is now the TU of 0x4b2530/0x4b26f0 only (segment 0x4af221..0x4b2820, pair 0x4b2800; 0x4b26f0 is a std::string::insert COMDAT
// instance). The geometry code 0x4b5920..0x4b6800 (pair 0x4b69c0) is unk_4b5920.cpp and the message pump 0x4b69f0 (pair 0x4b6a90) unk_4b69f0.cpp.
#include "unk_4b2530.h"
#include <math.h>
#include <string.h>
#include "unk_468c40.h"
#include "unk_41c390.h"
#include "unk_40c280.h"

// 2026-12-24 (iteration 336): ObjVec / ObjInsert were the std::vector::push_back. Previous lines: commit f36ec135.

// FUNCTION: RALLYTROPHY 0x4b2530
void ModelFile::Attach(SceneNode* obj, int parent)
{
    // 2026-12-15 (iteration 237): SceneNode::AttachTo 0x4b2b30 (was `((ModelPart*)obj)->SetParent(objects[parent-1])`, the retired ModelPart method)
    if (parent) obj->AttachTo(objects[parent-1]);
    else parts.push_back((ModelObject*&)obj);
    objects.push_back(obj);
}

// FUNCTION: RALLYTROPHY 0x4b26f0
// SYMBOL: ?insert@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@IABV12@II@Z
typedef void Generated_4b26f0();
typedef std::string& (std::string::*StringInsertSub)(unsigned int, const std::string&, unsigned int, unsigned int);
StringInsertSub g_stringInsertSub_4b26f0 = &std::string::insert; // the address-of forces the out-of-line instance
