// Globals of the code that builds and walks the triangle trees (BoundsNode, BoundsTree in tri_collector.h).
// Read by bounds_tree.cpp, tri_collector.cpp and stage_animals.cpp.
#ifndef BOUNDS_TREE_H
#define BOUNDS_TREE_H
#include "tri_collector.h"
extern Tri* g_walkTriangles;     // the triangles of the tree being walked [0x508500]
extern int g_minSplitTriangles;  // a node with fewer triangles is not split [0x4f6048]
#endif
