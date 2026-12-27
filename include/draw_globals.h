#ifndef DRAW_GLOBALS_H
#define DRAW_GLOBALS_H
// DrawContext (0x194 bytes, vtable 0x4e29ec): per-frame scene draw lists. See analysis/range-4b7a40.md.
#include <string>
#include <vector>
#include <string.h>
#include <stddef.h>
#include "rallytrophy.h"
#include "scene_object.h"

#include "draw_context.h"

#include "draw_queue.h"
extern DrawQueue g_drawQueue;  // 0x57bda0
extern int g_drawStamp;  // 0x502470

#endif
