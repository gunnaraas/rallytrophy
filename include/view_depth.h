// The depth of a point in view space: the z of p times the view matrix. For the quads handed to RenderDevice::DrawQuad.
#ifndef VIEW_DEPTH_H
#define VIEW_DEPTH_H
#include "vec3.h"

inline float ViewDepth(const float* view, const Vec3& p)
{
    return p.x * view[2] + p.y * view[6] + p.z * view[10] + view[14];
}

#endif
