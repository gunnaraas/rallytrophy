// Steered reference version of RaceSession::Run (0x4921d0), from loop iteration 70 (2026-12-08).
// NOT built: 16 differing bytes at the original size 3171, with steering (int pad[4], char number[5],
// LoadTask* tasks[8], char digits[32], chained label stores) that reproduces the original frame layout.
// Left: the single-player loop's mode->Slot10(0,0) vtable load (edx and hoisted; original eax after m_car).
// If that is solved, port this into src/unk_491fb0.cpp and tag the steering `// fakematch:`.

// (reference) RALLYTROPHY 0x4921d0
// 3125 vs 3171 bytes; same structure and calls as 0x492e40 plus the demomode and round loops. Differences:
// register allocation, stack layout (A/B/C slots) and the shared zero register of the loop counters.
// Tried 2026-10-30 night: ~30 variants; pad[12]/&pad[8] (unused CarInput arg) restores the 0x98 frame (281->260 insns); step ternary forms, block[4] as tasks, local declaration order, volatile rect zero stores no help; still differs: original stack order is result,number,title,(tasks|name|rect),16B unknown,text (ours puts the scoped block lowest), rect built from 4 immediate stores + reload, unk2c - best load order.
// demo != 0: replays data/replay/demomode<N>.rep; else one pass per local player. Returns the last loop result.
// Re-pass 2026-11-01: ~20 variants (block locals hoisted to function scope in several orders, pad/result/number/title declaration order, u=mode->unk2c local/volatile/StageProgress* forms for the unk2c-best load order, pad 10-14); all 260-292 insns differ, a unk2c local drops 30 bytes the wrong way; locals hoisting does not move the block slot. Still 3125 vs 3171 bytes.
// Pass 2026-11-13: 260 -> 197 insns differ (3125 -> 3156 vs 3171 bytes): result assigned after DAT_00565508 and per-branch (result = F(1)); idx + 1 instead of a `next` local; m_localPlayers[i] indexed twice in the zeroing loop; ReplayName::Assign inlines its Eos, Append keeps total inside if (n>0); G5_endFrame-style FUN_00432b00 call after the demo name's scope; (a default RectArg ctor + volatile zero stores gave 211 -> 197 but is a volatile hack, not kept: the original stores four immediates and reloads them). Open: 0x4923xx unk2c load order, camera far plane fld/fstp, zero reg for rect stores, delete m_unk0c via ecx.
// Rung 10 2026-12-05: 1535 -> 1493 differing bytes, 3154 -> 3168 vs 3171 bytes, insdiff --norm 371 -> 18 lines. Levers: the
// "rect" is a float colour (RectArg; renderer Clear slot 0x58, as ShadowColor) passed as a temporary; `cameraDistance` local
// (fld/fstp far plane, as RunAttract); `step = unk28; step += 8 / 3` (load before the test); named `stageNumber` and
// `font` locals; std::char_traits<char>::copy in ReplayName::Append/CameraName::Assign (xstring's _Tr::copy). The seven
// 1.00 debug-log sites are restored with DEBUG_LOG (no effect on the 1.01 code here). Left: the single-player loop's
// Slot10 vtable load (orig eax after the m_car store; ours edx hoisted; 11 store-order permutations, no-car-local and
// self/game locals tried) and the frame: orig result -140, number -136, title -128, block -112, 16B unused -96,
// text -80, total -64, digits -60 (32B?), CarInput arg -28; ours puts the block lowest (-140). pad[12] still steers it.
// Iteration 69 2026-12-08 (rung 2): the 3 missing bytes are disp8 vs disp32 frame operands (orig [esp+0x80] EH-state store), i.e. only the layout. Orig order is result,number,title,name(-112),tasks(-96, the "16B"),text,total,digits; ours puts tasks/name (they share a slot) lowest. 16 variants, no change: tasks/total hoisted to function scope after result/text/title/number (layout identical, tasks still shares name's slot), tasks via pointer walk, a later dummy address-taken block, pad[12] -> unused[4] real local (frame shrinks, 3276 bytes). Slot layout does not depend on declaration order here.
int RaceSession::Run(RaceMode* mode, int demo, BYTE a, BYTE b)
{
    int pad[4];
    int result;
    m_unk30 = demo;
    DAT_00565508 = 0;
    result = 1;
    m_unk19 = a;
    m_unk1a = b;
    LoadingLabel* label = new LoadingLabel;
    TitleString text;
    TitleString title;
    char number[5];
    int rally = mode->unk28;
    title += FUN_00405380(rally + 0xb4);
    title += " - ";
    if (!DAT_00501458) {
        title += FUN_00405380(0x1a);
        title += " ";
        int stageNumber = mode->unk2c;
        _itoa(stageNumber, number, 10);
        title += number;
    } else {
        title += FUN_00405380(0x2a);
        title += " ";
        title += FUN_00405380(0x1b);
        title += " ";
        int stageNumber = mode->unk2c;
        _itoa(stageNumber - ((StageProgress*)((char*)DAT_0056b0c8 + 0x3680))[rally].best, number, 10);
        title += number;
    }
    title += "\n";
    text = title;
    text += FUN_00405380(0x136);
    TextRenderer* font = DAT_0056b0c8->text;
    label->size = 0;
    label->font = font;
    label->SetText(text.c_str());
    label->SetValue(rally);
    label->x = 0.0f;
    label->y = 0.5f;
    label->SetProgress(0.0f);
    DAT_0056b0c8->FUN_00432b30(3, 0);
    ViewManager* view = new ViewManager;
    m_view = view;
    DrawContext* helper = new DrawContext;
    m_unk0c = helper;
    view->name.Assign("Car camera");
    float cameraDistance = DAT_005012f8;
    view->farPlane = cameraDistance;
    view->nearPlane = 0.2f;
    view->fov = 1.3508849f;
    mode->m_camera = (RaceCamera*)view;
    mode->unk38 = (int)helper;
    DEBUG_LOG("load track");
    mode->CreateStage((int)label, DAT_00501458);
    Stage* stage = mode->m_stage;
    m_stage = stage;
    DEBUG_LOG("setup shadows");
    FUN_004701b0((char*)stage + 0x1c4);
    DEBUG_LOG("upload textures");
    {
    LoadTask* tasks[8];
    tasks[0] = (LoadTask*)((char*)stage + 0xd4);
    tasks[1] = (LoadTask*)((char*)DAT_0056b0c8 + 0x1393e4);
    tasks[2] = (LoadTask*)((char*)DAT_0056b0c8 + 0x139404);
    int total = 0;
    for (int i = 0; i < 3; i++) {
        total += tasks[i]->Count();
    }
    text = title;
    text += FUN_00405380(0x138);
    label->size = 50;
    label->SetText(text.c_str());
    label->y = label->x = 0.5f;
    int done = 1;
    for (int t = 0; t < 3; t++) {
        LoadTask* task = tasks[t];
        for (int i = 0; i < task->Count(); i++) {
            float all = (float)total;
            task->Step(DAT_0056b0ac);
            label->SetProgress((float)done / all);
            done++;
        }
    }
    }
    delete label;
    CreateCountdown();
    mode->FUN_00486650((int)DAT_0056b0ac);
    ((ObjA*)((char*)DAT_0056b0c8 + 0x139424))->FUN_004ae1f0(DAT_0056b0ac);
    if (DAT_0056b0b0) {
        for (int i = 0x20; i < 0x44; i++) {
            DAT_0056b0b0->LoadSpeech(i);
        }
    }
    m_mode = mode;
    DAT_005654fc = 0;
    DAT_00565500 = 0;
    m_unk34 = new CarInput(DAT_0056b0cc, pad);
    m_unk34->FUN_004588d0();
    if (m_unk30) {
        Player* player = mode->m_localPlayers[0];
        player->active = 1;
        mode->m_localPlayer = player;
        Car* car = player->car;
        m_car = car;
        DAT_0056b0c8->FUN_00432b30(1, 1);
        {
        ReplayName name;
        char digits[32];
        _itoa(m_unk30, digits, 10);
        name.Assign("data/replay/demomode");
        name.Append(digits);
        name.Append(".rep");
        car->FUN_00465530(name.c_str());
        FUN_00493650(1);
        }
    } else {
        int step = mode->unk28;
        if (DAT_00501458) {
            step += 8;
        } else {
            step += 3;
        }
        if (DAT_00501464 >= 2) {
            int again = 1;
            do {
                if (DAT_00501464 != 3) {
                    mode->Slot8();
                }
                for (int i = 0; i < (int)mode->m_localPlayers.size(); i++) {
                    mode->m_localPlayers[i]->active = 0;
                    mode->m_localPlayers[i]->FUN_00491370();
                }
                for (int idx = 0; idx < (int)mode->m_localPlayers.size();) {
                    if (idx + 1 == (int)mode->m_localPlayers.size() && DAT_00501464 == 2) {
                        DAT_00565500 = 1;
                    } else {
                        DAT_00565500 = 0;
                    }
                    Player* p = mode->m_localPlayers[idx];
                    Car* car = p->car;
                    p->active = 1;
                    mode->m_localPlayer = p;
                    m_car = car;
                    car->FUN_0045a850();
                    mode->Slot10(0, 0);
                    DAT_0056b0c8->FUN_00432b30(step, 1);
                    DEBUG_LOG("enter loop");
                    int r = FUN_00493650(0);
                    mode->SendState(3);
                    again = 0;
                    if (r > 0) {
                        mode->Slot10(1, 0);
                        DEBUG_LOG("update records");
                        mode->SubmitRecords(0);
                        m_car->FUN_0045a850();
                        DEBUG_LOG("set replay music");
                        DAT_0056b0c8->FUN_00432b30(1, 1);
                        DEBUG_LOG("enter loop");
                        r = FUN_00493650(1);
                        p->active = 0;
                    }
                    if (r == -1) {
                        again = 1;
                        break;
                    }
                    if (r == -2) {
                        again = 0;
                        goto multiDone;
                    }
                    idx = idx + 1;
                }
            } while (again);
        multiDone:
            result = -2;
        } else {
            mode->Slot8();
            for (int i = 0; i < (int)mode->m_localPlayers.size(); i++) {
                mode->m_localPlayers[i]->active = 0;
                mode->m_localPlayers[i]->FUN_00491370();
            }
            for (int idx = 0; idx < (int)mode->m_localPlayers.size();) {
                if (idx + 1 == (int)mode->m_localPlayers.size()) {
                    DAT_005654fc = mode->unk248;
                    DAT_00565500 = 1;
                } else {
                    DAT_005654fc = 0;
                    DAT_00565500 = 0;
                }
                Player* p = mode->m_localPlayers[idx];
                Car* car = p->car;
                m_car = car;
                p->active = 1;
                mode->m_localPlayer = p;
                mode->Slot10(0, 0);
                DAT_0056b0c8->FUN_00432b30(step, 1);
                int r = FUN_00493650(0);
                mode->SendState(3);
                if (r > 0) {
                    mode->Slot10(1, 0);
                    if (DAT_00501472) {
                        (*(ObjB**)((char*)DAT_0056b0c8 + 0x2dd0))->FUN_004042c0();
                        (*(ObjC**)((char*)DAT_0056b0c8 + 0x2dcc))->FUN_0044e650();
                    }
                    mode->SubmitRecords(0);
                    mode->SubmitRally();
                    m_car->FUN_0048e660();
                    mode->Slot11(0, 0);
                    DAT_0056b0c8->FUN_00432b30(1, 1);
                    result = FUN_00493650(1);
                    p->active = 0;
                } else {
                    result = r;
                }
                if (result <= 0) {
                    break;
                }
                idx = idx + 1;
            }
        }
    }
    DAT_0056b0c8->FUN_00432b00();
    if (DAT_0056b0b0) {
        for (int i = 0x20; i < 0x44; i++) {
            DAT_0056b0b0->ReleaseSpeech(i);
        }
    }
    {
        ((RaceDeviceSlots*)DAT_0056b0ac)->Clear(RectArg(0.0f, 0.0f, 0.0f, 0.0f));
        ((RaceDeviceSlots*)DAT_0056b0ac)->Slot24(1);
        ((RaceDeviceSlots*)DAT_0056b0ac)->Present();
    }
    delete m_unk34;
    m_unk34 = 0;
    mode->DeleteStage();
    m_stage = 0;
    DAT_0056b0bc->ClearKeys();
    delete m_view;
    delete m_unk0c;
    return result;
}
