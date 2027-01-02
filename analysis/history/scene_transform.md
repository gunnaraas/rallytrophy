# Attempt history: src/scene_transform.cpp

## Notes moved from the source (2027-01-01)

### file 0x4b5360

```text
Its own TU: the previous one ends with the ctype<wchar_t>::id initialiser pair 0x4b5320/0x4b5340;
this TU (0x4b5360..0x4b5910) ends with the pair 0x4b58f0/0x4b5910.
```

### SceneTransform::FromAxisAngle 0x4b5760

```text
Rotation matrix about the (unit) axis by angle radians. The sense is opposite to FromEuler's: about z, m[1] is -sin here and
+sin there.
The two shared products are `double` temporaries, narrowed with (float) casts at the subtractions, which keeps them in x87
registers.
```

### Vec3::operator* 0x4b5850

```text
asm-kept: the original's hand-written inline assembly: `this`/parameter/local operands set up right before the
X87Xform fxch/faddp st(5) schedule, results stored by name into the local (fstp [ebp-0x14]), then the C++ copy-out.
Row vector times a 3x3 rotation plus the translation row, returned by value. The original's asm takes the
ADDRESS of the pointer parameter (`lea edx, mat` instead of `mov`), so it multiplies by stack words instead of
*mat; kept as written. Matches as the original's own __asm block; the copy-out of r is compiler code.
History: analysis/history/quat.md
0x4b5850 is Vec3::operator*(const SceneTransform&). With the reference parameter,
`lea edx, mat` is the natural spelling of the bug above: in inline asm a reference parameter names its pointer slot.
```

## 2027-01-02: BasisMatrix::BasisMatrix 0x4b5430 in plain form

Three row assignments and two lines for the other numbers replace the copies through DWORD pointers.
