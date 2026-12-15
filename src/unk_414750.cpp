// Stage checkpoint / zone helpers 0x414750-0x414fb0.
// 2026-12-14 (iteration 173): segment 0x40c771..0x4147e0 only (Freeze 0x414750, CpRecord 0x4147a0); the rest moved to unk_4147f0.cpp / unk_414870.cpp.
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "rallytrophy.h"
#include "unk_414750.h"

// FUNCTION: RALLYTROPHY 0x4147a0
// SYMBOL: ??_GCpRecord@@UAEPAXI@Z
typedef void Generated_4147a0();
CpRecord::CpRecord() {}  // forces vtable + scalar deleting dtor emission
CpRecord::~CpRecord() {}  // original: folded into 0x402c90

// FUNCTION: RALLYTROPHY 0x414750
// SYMBOL: ?_Freeze@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXXZ
// std::string::_Freeze(), with _Grow(_Len) expanded inline; the Stage code calls it out of line from begin()/end().
// 2026-12-15 (iteration 222): was the FreezeStringData::Freeze copy below (a std::string view); now the <xstring> member itself.
// Explicit instantiation, as in src/unk_4024f0.cpp: emits the out-of-line _Freeze (and the other members, as COMDATs).
template class std::basic_string<char>;

#if 0 // 2026-12-15 (iteration 222): replaced by the explicit instantiation of std::string::_Freeze above
void FreezeStringData::Freeze()
{
    char* p = data;
    if (p && p[-1] != 0 && p[-1] != -1) {
        unsigned int n = length;
        if (n > 0xfffffffd) Xlen();
        if (n == 0) {
            --p[-1];
            data = (char*)n;
            length = n;
            capacity = n;
        } else {
            Copy(n);
        }
    }
    if (data) data[-1] = -1;
}
#endif
