# Leads

Patches and notes for functions that are not exact yet. Only `Stage::InitEnvironment` is left; its notes stand above the function in
`src/stage.cpp`.

`math_forceinline_rule.patch` is no function but a header rule: small members of the math classes `__forceinline`, with plain bodies of
Stage::Stage and Car::Car. Car::Car (4 bytes) and ModelFile::ReadMesh (16 bytes) are not exact with it. See NOTES-log.md, "The header rule".

The leads of functions that became exact, and the plans for types that are done, were removed on 2026-12-27. Older notes still name
them; the last commit that has them is ce3d3b99 (`git show ce3d3b99:analysis/leads/NAME`).
