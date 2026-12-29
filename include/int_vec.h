// The out-of-line vector<int> resize (0x4b83a0).
#ifndef INT_VEC_H
#define INT_VEC_H
#include <vector>
#include "mesh_chunk.h"

class IntVec : public std::vector<int> {
public:
    void Resize(unsigned int n, const int& x);       // 0x4b83a0
};

#include "mesh_model.h"
#endif
