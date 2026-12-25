# Attempt history: src/car_particles.cpp (formerly src/unk_47c460.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x47d500 `Particle* CarParticles::SpawnCoreB(float rate)`

Spawn core B: like core A with an integer 0..256 chance and no rate argument.
Rung 10 (2026-12-06): the same BODY_TRANSFORM() x87 block as core A (not BodyTransform: 1073 vs 1125 bytes);
`(float)fabs` puts `xor esi,esi` before the first compare; AddTo(v, ...) gives the original fld order.
Old history:
Was: not matching (1073 vs 1125 bytes), marker RALLYTROPHY 0x47d500
The original transforms the point with a hand-written x87 block (it saves ebx for it and keeps all nine
products on the FPU stack); BodyTransform compiles to a shorter sequence (1073 vs 1125 bytes), the rest of the
function lines up. local is copy-constructed from the car position (as in cores A and C).
