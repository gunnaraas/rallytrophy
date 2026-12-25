Probes with a forced inline budget for Stage::InitEnvironment (iteration 342, part 7). Paths need fixing.

- proxy_size.patch: hook 107180fd of tools/c2trace/proxy.c also reads `size.txt` ("NAME_PART N") and sets the caller's node count before the
  budget is computed. A form can then be judged without the right body size. Diagnosis only: the result is not the real build.
- sz.py: `probe` compiles a form, finds with inlsim.py the sizes that leave the original's calls, and compiles again with one of them.
  `webs` prints the batch of web numbers freed by the split at the ring counter, and the numbers taken by the split at the constant 2.
- t1.py, r4.py, r7.py, r8.py, r12.py: the forms.
- proxy_blocks_bump.patch (iteration 348): `@B` lines (webs per block, webs that pass through) that explain each priority; with a file `bump.txt` the new Sky's web gets priority 72.
  Diagnosis only. With it the lead initenvironment_348_surfaceid_after_sources.patch compiles to the original.
