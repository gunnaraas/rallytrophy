# Attempt history: src/mesh_list.cpp

## Notes moved from the source (2027-01-01)

### MeshList::MeshList and MeshList::Copy

MeshList::Copy needs a function in front of it (the first one of a unit compiles with a cloned epilogue); that is the
constructor, which the linker folded with 0x40c6f0, not Count.
