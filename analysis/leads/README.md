# Leads

Patches and notes for functions that are not exact yet. Only `Stage::InitEnvironment` is left; its notes stand above the function in
`src/stage.cpp`.

`math_forceinline_rule.patch` is no function but a header rule: small members of the math classes `__forceinline`, with plain bodies of
Stage::Stage and Car::Car. Car::Car (4 bytes) is not exact with it, and the symbol count of Stage::LoadConfig has to be settled again. See
NOTES-log.md, "The header rule" and "The header rule, second try".

The leads of functions that became exact, and the plans for types that are done, were removed on 2026-12-27. Older notes still name
them; the last commit that has them is ce3d3b99 (`git show ce3d3b99:analysis/leads/NAME`).
