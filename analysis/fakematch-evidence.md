# The fakematch tags against the 1.00 build

The 1.00 build was compiled from an earlier state of the same source ([tools/v100.py](../tools/v100.py)). On 2027-01-02 every `fakematch:` tag was
tested against it: the 1.00 source is ours plus the edits that analysis/history names, and both the tagged form and the plain form were compiled.
Tags that are gone since then keep their row. The trick is the start of the tag's text.

What the verdict says:

- **in both builds** (60): the plain form is wrong in 1.00 as well, although the code around it differs. So the effect is no accident of one build. It does
  **not** prove that our wording is the original's.
  Example: the reference in the driveshaft loop of `Car::ProcessContacts` had this verdict, and the same day a form without it was found that fits both
  builds equally well.
- **speaks against it** (2): 1.00 has the plain form, or the number that the trick depends on fits 1.01 only.
- **open** (70): the function is the same in both builds, is missing in 1.00, or differs too much to tell.

The column "1.00" is the class that tools/v100.py gives the function. "Distance" is the number of instruction lines that differ from the 1.00 function;
"window" means the instructions in which the tagged and the plain form differ, looked up in the 1.00 function; "same code" means that only member offsets
and addresses differ.

Car's member offsets differ in 1.00, and offsets affect the order of operands. The rows of `Car::ProcessContacts` and `Car::UpdateWheelContact` were
measured with the 1.01 offsets; with the 1.00 offsets ([history](history/car_damage.md)) our ProcessContacts is exact there, and UpdateWheelContact is exact
without its two references and Vec3::Y(). Other rows of Car functions may be too pessimistic for the same reason.

| File | Function | Trick | 1.00 | What the 1.00 build shows | Verdict |
|---|---|---|---|---|---|
| include/animal_path.h | 0x416f30 | __forceinline constructor; as `PathPoint() {}` Stage::LoadAnimal calls it out of line … | changed | 1.00 expands the constructor too: distance 2 tagged, 3 plain, the tagged window is in the 1.00 code, the plain one is not; left over is one pooled state constant | in both builds |
| include/car.h | 0x45e480, 0x466520 | setters for Car::Car and SetSuspensionPreset; with plain stores both functions differ. | changed | SetSpringConst / SetBumper / SetDamping: the constructor differs too much (distance 1172); plain stores 1199 / 1216 / 1191, their windows are only found with the setters | in both builds |
| include/car.h | 0x458b30 | a setter for CarInput::Update only; the other writers of this pair are exact either way. | changed | same code as the 1.00 function; two plain stores 8 lines off | in both builds |
| include/car.h | 0x4013c0 | a setter for RecPool's playback only; a plain assignment differs in 11 bytes there. | none | the 1.00 playback is another text (similarity 0.46), neither window found | open |
| include/car.h | 0x45e480 | SoundSource and SampleHolder pairs, read through Slot(), not SoundSlot members; with those … | changed | the constructor differs too much (distance 1172); plain form not built | open |
| include/car_light.h | 0x45e480 | setters for Car::Car; with any of them as a plain store its length differs. | changed | the constructor differs too much (distance 1172); the fld/fstp argument copies are in 1.00 too: with plain SetBias / SetExponent 901 / 897 lines differ instead of 512 (registers masked); SetMirror makes no difference | in both builds |
| include/car_particles.h | 0x464530 | our setter, for Car::AttachStage only; with `dust.texture = ...` and so on 26 bytes of it … | changed | 1.00 expands SetEnvironmentMap here; distance 44 tagged, 45 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| include/dot_product.h | 0x470940, 0x471ab0 | __forceinline; as plain inline 1009 bytes of ParallelShadow::Prepare and 707 of … | changed | Prepare: distance 149 tagged, 174 plain, the tagged window is in the 1.00 code, the plain one is not. No difference in ProjectMeshes | in both builds |
| include/drivetrain.h | 0x4658a0 | SetGear and SetEngineSpeed serve Car::SetState only; with plain stores 114 bytes of it … | changed | distance 91 tagged, 128 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| include/light.h | 0x464530, 0x45e480 | the setter is ours; with a plain store 20 bytes of Car::AttachStage differ, which … | changed | 1.00 copies the intensity with fld/fstp too (AttachStage) | in both builds |
| include/list.h | 0x461a40 | Remove written out, the next node in a local: ~Car 0x461a40 is exact only so (else … | changed | ~Car: distance 204 tagged, 241 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| include/scene_object.h | 0x411600, 0x45e480 | m[] and the rows by name; `MatrixRow row[4]` changes LoadConfig (0x411600), rows that … | changed | LoadConfig agrees with 1.00 up to a symbol-count tie with the tagged text; `MatrixRow row[4]` not built | open |
| include/sky.h | 0x475b20 | needed by Sky::AddRing only; with direct stores to `params` that function is 6 bytes shorter. | changed | exact in both builds (1.00 has other flags and blends); plain 33 lines off | in both builds |
| include/sound.h | 0x40ebc0 | an accessor with one user, ~Stage (0x40ebc0); with the member itself that function is 4 … | changed | distance 44 tagged, 127 plain; the rest is the list destructor of 1.00 | in both builds |
| include/spring_follower.h | 0x45e480 | the setter is ours and serves Car::Car only. Five stores there come out in … | changed | the constructor differs too much (distance 1172); distance 1172 tagged, 1200 plain | in both builds |
| include/sprite.h | 0x463940, 0x45e480 | setters for Car::LoadTextures and Car::Car; with plain stores their lengths … | numbers | LoadTextures differs in numbers only; in the constructor SetEffect makes no difference | open |
| include/vec3.h | 0x45e480, 0x4137c0, 0x4b0e90 | small members of Vec3, Vec2, MatrixRow and SceneTransform are __forceinline (not the … | changed | InitEnvironment is the same code as 1.00 with it, 24 lines off with plain inline; ReadMesh distance 109 tagged, 209 plain | in both builds |
| include/wheel.h | 0x45e480 | this setter, the next three and SetRadius are for Car::Car; with plain stores its length … | changed | the constructor differs too much (distance 1172); plain SetInertia 1252 and SetDriven 1176, their windows are only found with the setters; the SetFf pair is undecided (1164) | in both builds |
| include/wheel.h | 0x45bc20 | an accessor with one user; with the member read directly Car::PhysicsStep is 14 bytes … | changed | PhysicsStep: two lines left with it, plain 28 more | in both builds |
| src/ai_driver.cpp | 0x49c130 | the parentheses around the two products only add one entry to the compiler's scheduling window. | numbers | same instructions, other numbers | open |
| src/ai_driver.cpp | 0x49c130 | y before x and z, also in the other two perpendiculars; with x, y, z 32 bytes differ. | numbers | same instructions, other numbers | open |
| src/ai_driver.cpp | 0x49d970 | the names step1, step2 and offset are picked for the frame slots (tools/localslots.py): `side` … | changed | the names show in the unwind table only; the 1.00 table was not compared | open |
| src/ai_driver.cpp | 0x49d970 | `while (acc < look)` with its test written twice; as that plain loop the function is 2636 … | changed | same code as the 1.00 function; `while` 167 lines off | in both builds |
| src/ai_driver.cpp | 0x49e3d0 | `spline` and `t2` are at function scope; the counts of shared expressions decide which … | numbers | same instructions, other numbers | open |
| src/ai_driver.cpp | 0x49e3d0 | the parentheses around the first product; without them 4 bytes differ. | numbers | same instructions, other numbers | open |
| src/ai_driver.cpp | 0x49e3d0 | a double; as a float the function is 3572 bytes instead of 3592. | numbers | same instructions, other numbers | open |
| src/ai_obstacles.cpp | 0x49ffa0 | the position is read through oc->body, the velocity through ocb (the same body). | same | same text in both builds | open |
| src/ai_obstacles.cpp | 0x49ffa0 | the local `body` beside ocb. | same | same text in both builds | open |
| src/ai_obstacles.cpp | 0x4a0420 | the parentheses keep a separate x87 copy of each component. | same | same text in both builds | open |
| src/ai_obstacles.cpp | 0x4a0420 | a double summed in two statements; `dotV2 + dotA2` gives 2 differing bytes. | same | same text in both builds | open |
| src/car.cpp | 0x45e480 | appends with the length passed in; see its only use, in the constructor. | changed | the constructor differs too much (distance 1172); not separated from the slash tag | open |
| src/car.cpp | 0x45e480 | a helper for the constructor; with stricmp at each place the constructor has another length. | changed | the constructor differs too much (distance 1172); 1128 with stricmp written out; only the inline budget changes | open |
| src/car.cpp | 0x45e480 | takes the length from a local; with `dir += "/"` one operand order differs (1 byte). | changed | no difference in the 1.00 mode | open |
| src/car.cpp | 0x45e480 | `light`, and `go` below, are shared by all branches; declared in each of them, 3 or 4 bytes … | changed | the constructor differs too much (distance 1172); plain form not built | open |
| src/car.cpp | 0x45e480 | the sprite helper writes the light's color and colorAlpha; with Light::SetColor and a … | changed | the constructor differs too much (distance 1172); 1158 with SetColor; only the inline budget changes | open |
| src/car.cpp | 0x463940 | Sprite::SetTexture, meters / lightTex, `braking` and the `!= 0` tests supply inline nodes; | numbers | same instructions, other numbers | open |
| src/car.cpp | 0x463940 | `damaged` and `windows` are stored separately, not chained, to supply the last 14 nodes of … | numbers | same instructions, other numbers | open |
| src/car.cpp | 0x464530 | a local used once; without it 251 bytes differ. | changed | 1.00 passes the value with fld / push / fstp too, as the local does; the plain argument gives mov / push | in both builds |
| src/car_body.cpp | 0x41ca70, 0x41fc60 | __forceinline; as plain inline, 1533 bytes of Collide and 5250 of CollideWith differ. | changed | Collide is another text in 1.00 (distance 969 tagged, 966 plain), CollideWith differs in numbers only | open |
| src/car_body.cpp | 0x41ca70 | the parentheses keep an x87 copy; without them 6 bytes differ. | changed | the window is not in 1.00; no difference | open |
| src/car_body.cpp | 0x41ef60 | the sum in two statements; one expression loads the z product first. | changed | same code as the 1.00 function; one expression 20 lines off | in both builds |
| src/car_body.cpp | 0x41fc60 | Scale() reads c->imp through a reference; three per-component lines swap products … | numbers | same instructions, other numbers | open |
| src/car_collision.cpp | 0x4581f0 | redundant parentheses; they move the end of a scheduling window to where the original has … | none | not located: the 1.00 PhysicsStep does not call it | open |
| src/car_damage.cpp | 0x459910 | fy and fz, and all three in the trunk and hood loops, have one use; with the members … | changed | tagged text leaves 2 lines (one sum elsewhere); with the members 145 lines off | in both builds |
| src/car_damage.cpp | 0x459910 | `local` is read once; without the references 110 bytes differ. | changed | 2 lines left; without the references 36 off | in both builds |
| src/car_damage.cpp | 0x459910 | `local` is read once; without the references 110 bytes differ. | changed | 2 lines left; without the references 36 off | in both builds |
| src/car_damage.cpp | 0x459910 | sums from x over z to y, also in the two loops below; d.SquaredLength() gives … | changed | 2 lines left; SquaredLength 18 off | in both builds |
| src/car_damage.cpp | 0x459910 | the reference; r->pos.x and r->pos.y give 12 differing bytes. | changed | 2 lines left, plain 4 more; the two lines are in the same loop, so weaker | in both builds |
| src/car_debris.cpp | 0x47b730 | the frame time twice; with one variable Render is 2106 bytes long, not 2113 (about 2,450 … | numbers | same instructions, other numbers | open |
| src/car_debris.cpp | 0x47c1a0 | adds through local copies to place the next call's argument push as in the original; `a.x = a.x … | same | same text in both builds | open |
| src/car_input.cpp | 0x458b30 | our accessor with one user; with the member read directly, Update is 1389 bytes long, not … | changed | same code as the 1.00 function; member 6 lines off | in both builds |
| src/car_light.cpp | 0x46ea20 | t is used again for the depth; with a local of its own 19 bytes differ. | numbers | same instructions, other numbers | open |
| src/car_mirror.cpp | 0x464c10 | z before y; y first gives 3 bytes too few. ViewManager::UpdatePose needs the same order in its … | numbers | same instructions, other numbers | open |
| src/car_mirror.cpp | 0x464ef0 | z before y; y first gives 3 bytes too few. ViewManager::UpdatePose needs the same order in its … | numbers | same instructions, other numbers | open |
| src/car_mirror.cpp | 0x464ef0 | Z() for the density alone; the original copies x and y as integers and z over the x87 stack. | numbers | same instructions, other numbers | open |
| src/car_physics.cpp | 0x45bc20 | a setter with one user; with two assignments 28 bytes of PhysicsStep differ. | changed | 1.00 differs by the missing CollectNearbyGeometry call; 2 lines left, plain 11 | in both builds |
| src/car_physics.cpp | 0x45bc20 | a helper of PhysicsStep only, per component; with CarBody::AddForceAt, the same in the plain … | changed | 2 lines left and both are in the first expansion of this helper; CarBody::AddForceAt 199 off. Its wording is not settled | in both builds |
| src/car_physics.cpp | 0x45bc20 | the square is stored in s; `s * s * s * s * -3.0f` in the call gives 3 differing bytes. All 13 … | changed | 2 lines left, plain 4 | in both builds |
| src/car_physics.cpp | 0x45bc20 | declared first; `Vec3 downForce = b->Up();` gives 17 differing bytes. | changed | 2 lines left, plain 4 | in both builds |
| src/car_physics.cpp | 0x45bc20 | the local is read once; the product in the call gives 121 differing bytes. | changed | 2 lines left, plain 6 | in both builds |
| src/car_physics.cpp | 0x45c700 | two fields are read and written through references, and suspensionTop.y is read through … | changed | same code as the 1.00 function; plain rate 13, height 6, Y() 4 lines off | in both builds |
| src/car_physics.cpp | 0x45c700 | the name is picked for its frame slot (tools/localslots.py), which only the unwind code … | changed | the name shows in the unwind table only; the 1.00 table was not compared | open |
| src/car_rain.cpp | 0x46e430 | the reference is read once; bodyObject->world itself gives 43 differing bytes. | changed | same code as the 1.00 function; plain 14 lines off | in both builds |
| src/car_sounds.cpp | 0x467440 | the class and the order of the sum; with Vec3::Length() 6 bytes of UpdateSounds differ. | changed | UpdateSounds is another text in 1.00 (distance 668 tagged, 657 plain), no window found | open |
| src/car_sounds.cpp | 0x4666a0 | takes the Car and an index; with a SoundSource reference InitSounds is 2289 of 2361 bytes and … | changed | same code as the 1.00 function; the reference form 65 lines off | in both builds |
| src/city_light.cpp | 0x46eec0 | the volatile stores keep the three translation stores that the original overwrites; a plain cop … | same | same text in both builds | open |
| src/city_light.cpp | 0x46eec0 | CityLight's store groups are inline helpers; with plain stores or Vec3::operator= instead, … | same | same text in both builds | open |
| src/config.cpp | 0x4079c0 | a dead block with a `new`, found by trying; the unwind table shows that the … | same | same text in both builds | open |
| src/front_end_videos.cpp | 0x4526e0 | the volatile store keeps the loop's first argument push behind it; `float y2 = ...;` moves … | changed | same code as the 1.00 function but for one offset; plain store 11 lines off | in both builds |
| src/game.cpp | 0x430f60 | a __forceinline copy of Sprite::SetColor for BuildFrontEnd; the real one changes other … | changed | distance 375 tagged, 465 plain; 1.00 expands all colour stores, Sprite::SetColor is partly called | in both builds |
| src/game.cpp | 0x433bc0 | a local for the argument; passing the table read directly gives 12 differing … | none | RunArcade is another text in 1.00 (837 / 842), no window found | open |
| src/game.cpp | 0x436250 | the last color is copied through a Color temporary; without it 6 bytes differ. | numbers | same instructions, other numbers | open |
| src/game.cpp | 0x437cc0 | the sum in two statements; `size + x` gives 42 differing bytes. | numbers | same instructions, other numbers | open |
| src/ghost_race.cpp | 0x48fb10 | the pointer is read once; g_game->records.GetStageRecord(..) gives 472 bytes, not 471. | none | another text in 1.00 (232 / 242), no clear window | open |
| src/glyph_font.cpp | 0x4a97f0 | outer parentheses that mean nothing; without them, as in the x line, 776 bytes instead … | none | another text in 1.00 (230 / 229), no window found | open |
| src/high_score_menu.cpp | 0x42c400 | our helpers, used once each for the count of inline calls; without either, 721 bytes of … | changed | distance 47 tagged, 100 plain (254 without both) | in both builds |
| src/high_score_menu.cpp | 0x42c8e0 | our helper; written out at its two uses in Frame, that function has 88 nodes too many for the … | changed | undecided: 752 tagged, 745 plain | open |
| src/input_mouse.cpp | 0x4b6d40 | held by MouseState, not as MouseInput's static member as in the original, which would renumber … | same | same text in both builds | open |
| src/mesh_set.cpp | 0x4021b0 | a pointer local read twice is not copy-propagated, so idx addresses [idx*12 + b]. | same | same text in both builds | open |
| src/mesh_set.cpp | 0x4021b0 | second (folded) read of nb, see above … | same | same text in both builds | open |
| src/model_cache.cpp | 0x4ae0e0 | the pointer; with object->meshes at the two places 124 bytes instead of 120 (336 forms, none … | same | same text in both builds | open |
| src/model_cache.cpp | 0x4ae4b0 | five to seven inline sites in front of the first throws (0-2: 1077 bytes, 3-4: 1114 … | changed | 1.00 has no "create vb" log line; with that line gone five calls are 141 lines off, one to four calls 42, none 62: the number fits 1.01 only | speaks against it |
| src/model_file.cpp | 0x4b0a30 | a second name for blocks; blocks.insert(blocks.end(), 1, object) gives 659 bytes instead … | same | same text in both builds | open |
| src/model_triangle_cache.cpp | 0x4a6e50 | the flags byte is addressed through the bounds, not `this`. | changed | no difference: 114 tagged, 114 plain | open |
| src/model_triangle_cache.cpp | 0x4a7170 | the second loop copies *it for the queue after the light store. | none | another text in 1.00 (similarity 0.28); plain form not built | open |
| src/net_race.cpp | 0x4831c0 | one-use local, m_peer load after the buffer setup … | changed | distance 198 tagged, 203 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| src/net_race.cpp | 0x4831c0 | one-use local, loads id after delta*other test … | changed | distance 198 tagged, 219 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| src/pace_note_queue.cpp | 0x40b600 | the local is read once; `t < now - 5000` gives 444 differing bytes. | changed | 1.00 lacks the assist test; same code as the 1.00 function, plain 3 lines off | in both builds |
| src/parallel_shadow.cpp | 0x46fe80 | a throwaway derived class emits the vtable and the deleting destructor. | same | same text in both builds | open |
| src/parallel_shadow.cpp | 0x470940 | which values have names is a computed set; they decide the operand order. | changed | same code as 1.00 with the tagged text and one more global set at the start; the set of names was not varied in 1.00 | open |
| src/parallel_shadow.cpp | 0x470940 | only this row has a name; the two above are read directly. | changed | with the one global of 1.00 added: same code tagged, 10 lines off plain | in both builds |
| src/parallel_shadow.cpp | 0x470940 | a second name for g_shadowCentre; without it 8 bytes differ, with `d -= ...` … | changed | with the one global of 1.00 added: same code tagged, 6 lines off plain, 33 with whole vectors | in both builds |
| src/parallel_shadow.cpp | 0x471ab0 | __forceinline; as plain inline, 1176 bytes of ProjectMeshes differ. | changed | distance 214 tagged, 303 plain; 1.00 expands all three uses | in both builds |
| src/parallel_shadow.cpp | 0x471ab0 | a second name for g_shadowCentre; without it 16 bytes differ. | changed | distance 214 tagged, 216 plain; one window is in 1.00 with the name only; weak | in both builds |
| src/race_mode.cpp | 0x488aa0 | the reference gives the alpha a memory home; a plain float makes the function … | numbers | same instructions, other numbers | open |
| src/race_mode.cpp | 0x488c70 | a reference for the memory home, as in DrawSetup. | numbers | same instructions, other numbers | open |
| src/reflection_updater.cpp | 0x4b9d30 | __forceinline of Dot and SetInverseTranslation: as plain inline Update is 1670 and 1494 … | changed | 1.00 adds the position inside the loop; 5 lines left, plain inline 233 to 257 | in both builds |
| src/reflection_updater.cpp | 0x4b9d30 | the locals `scale` and `mesh` were found by a search. The number of named locals decides the op … | changed | 5 lines left, without `scale` 16, without `mesh` 7, without both 24; weak, as the remainder is the same kind of tie | in both builds |
| src/scene_object.cpp | 0x4b3050 | no `end` local; the loop conditions read m_end, as in draw_context.cpp … | none | another text in 1.00 (similarity 0.42); plain forms not built | open |
| src/scene_object.cpp | 0x4b3050 | declared above so `goto hit` skips no initializer … | none | another text in 1.00 (similarity 0.42); plain forms not built | open |
| src/scene_object.cpp | 0x4b3050 | kind 1 -> hit, kind 2 -> case 1 below (gives dec/je/dec/jne) | none | another text in 1.00 (similarity 0.42); plain forms not built | open |
| src/scene_object.cpp | 0x4b3050 | shared by kind 1 (five mask \|= statements instead of six) | none | another text in 1.00 (similarity 0.42); plain forms not built | open |
| src/service_menu.cpp | 0x44a420 | the volatile store keeps this copy behind the uv[2].x store … | changed | distance 343 tagged, 346 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| src/skid_marks.cpp | 0x4746b0 | int copy, loaded early and stored last (the original sinks the a.y store) | changed | distance 64 tagged, 66 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| src/skid_marks.cpp | 0x4746b0 | int copies load y/z before the alpha store and store them after v[0].v; the x local keeps … | changed | distance 64 tagged, 68 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| src/skid_marks.cpp | 0x4746b0 | the squared length in two steps; with delta.Length() the function is 969 bytes, not 972. | changed | distance 64 tagged, 70 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| src/skid_marks.cpp | 0x4746b0 | inv is a double, cast to float for x only; `delta *= 1.0f / len` gives 332 differing … | changed | distance 64 tagged, 69 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| src/sky.cpp | 0x475eb0 | computes the difference twice; with d.Length() the function is 15 bytes shorter. The original … | changed | distance 66 tagged, 135 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| src/sky.cpp | 0x475eb0 | a double; as a float, 403 bytes differ. | changed | distance 66 tagged, 69 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| src/sky.cpp | 0x475eb0 | reuses v for half the height; a variable of its own gets another stack slot. | changed | distance 66 tagged, 176 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| src/sound.cpp | 0x498ec0 | the macro's spelling is a guess (`1 ? (void)0 : DebugLog` and `if (0) DebugLog` give other _Eos … | changed | the macro is a real call in 1.00 | open |
| src/sound.cpp | 0x499340 | a second name for m_samples; without it 404 bytes instead of 402. A find-and-delete … | same | same text in both builds | open |
| src/stage.cpp | 0x40fcc0 | `total` and `first` are unused, left from the 1.00 build's single bar (0x40e4b0); without … | none | 1.00 uses both: the sum of the two sizes divides the progress of the bar, and the first size is converted to float | in both builds |
| src/stage.cpp | 0x4137c0 | a helper with one use, for the skid color; it stores alpha first, as the original does there. | none | same code as the 1.00 function; SetColor 125, stores 59 lines off | in both builds |
| src/stage.cpp | 0x411600 | a helper for LoadConfig only; four plain stores give 82 differing bytes, plain inline 1242. | changed | agrees with 1.00 up to a symbol-count tie; plain stores 51 to 59 lines off | in both builds |
| src/stage.cpp | 0x411600 | `* 1.0f / 255.0f` in the two Set4 calls supplies inline nodes; with `* (1.0f / 255.0f)` the … | changed | both forms fit 1.01 once the node count is right (the plain constant then leaves the 3-byte symbol tie); only the count is fixed by 1.00 | open |
| src/stage.cpp | 0x4137c0 | `cache` is there for its effect on register allocation; the 1.00 build is exact with … | none | same code as the 1.00 function; without it 10 lines off in both builds | in both builds |
| src/stage_animals.cpp | 0x417ee0 | the __forceinline PathPoint::operator= (plain ScenePoint::operator= is not inlined at that dept … | same | same text in both builds | open |
| src/stage_sign.cpp | 0x40a850 | boxA and boxB are read once each; without them 2080 bytes instead of 2098. | none | another text in 1.00 (488 / 494), one of three windows found | open |
| src/stage_sign.cpp | 0x40a850 | the parentheses around x's square only are chosen for the bytes. | none | another text in 1.00 (488 / 487), no window found | open |
| src/stage_sounds.cpp | 0x4150b0 | this line sits between two stores of ext; in front of `ext` it gives 15 differing bytes. | changed | same code as the 1.00 function; in front of `ext` 6 lines off | in both builds |
| src/stage_sounds.cpp | 0x416260 | an accessor with one user; &g_game->sfx[idx] is one inline site short (145 … | changed | same code as the 1.00 function; the member 38 lines off | in both builds |
| src/trace_ray.cpp | 0x4bb3a0 | `start` is used once, for t; with seg->start there 12 bytes differ, with `start` at every … | changed | another text in 1.00 (643 / 573), the sum for t is not identified there | open |
| src/trace_ray.cpp | 0x4bb3a0 | `cnt` is used once, by the loop's own counter; one variable for both gets the … | changed | another text in 1.00 (643 / 669); single windows are found for either form | open |
| src/track_select_menu.cpp | 0x443790 | a helper for three places in Run; written out there, Run's inlining differs. | changed | distance 1104 tagged, 1206 plain; distance only, weak | in both builds |
| src/tri_collector.cpp | 0x419770 | the doubles, the float copy of the length and the second use of zv; `s.Clear()` above … | changed | another text in 1.00 (343 / 342), windows are found for either form | open |
| src/triangle_math.cpp | 0x4b3470 | a discarded read; without it 2 bytes differ (u.x and ac.x change places above). | same | same text in both builds | open |
| src/vid_image.cpp | 0x4acd60 | the reference is read once; `width >> xShift` gives 28 differing bytes. | same | same text in both builds | open |
| src/view_manager.cpp | 0x456b10 | this order of the sum; MatrixRow::Normalize changes 112 bytes of UpdatePose. | changed | 1.00 normalizes the side row of the look-at camera in the order x, y, z, as MatrixRow::Normalize does: 745 tagged, 736 plain | speaks against it |
| src/view_manager.cpp | 0x456b10 | two statements, as `e` below; `c = d * 0.5f;` is 2 bytes longer, `e = hit - p0;` 18. The … | changed | 745 tagged, 765 plain, but no window found | open |
| src/wheel.cpp | 0x46c790 | a helper used once; the plain expression per component gives 28 differing lines. | changed | distance 617 tagged, 649 plain, the tagged window is in the 1.00 code, the plain one is not | in both builds |
| src/winmain.cpp | 0x4a3a00 | destroyed through the global and freed through a copy; `delete g_renderPluginLoader` is 3 bytes … | changed | 1.00 destroys another object at this place; no difference with registers masked | open |
