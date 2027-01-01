# Attempt history: src/scene_sphere.cpp

## Notes moved from the source (2027-01-01)

### SceneSphere::SetTriple (0x4b4cd0)

SceneSphere::SetTriple (0x4b4cd0) lies between SetPair 0x4b4c60 and SetQuad 0x4b4e80 in the original, so it belongs to
this TU.

### SceneSphere::AppendVertices (0x4b4530)

Evidence: ev_44ce6879226232bef8d09d13cf61fca678c7b7fff2086db9282a1d70f6dcbe48
The cursor is initialized only after the positive-count test; VC6 retains
the observed stack-slot copy. Vertex records have the observed 44-byte stride.

### SceneSphere::SetTriple (0x4b4cd0)

The z term is accumulated into a double temp in the original's fld order (p1, p2, p0); a single expression made VC6 emit p2 first.
