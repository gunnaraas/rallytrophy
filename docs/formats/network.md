# Network messages

From the source only: nothing was recorded. Transport: DirectPlay 8, port 0x7274, at most 6 players, connect version 0x10002.
Structs: `include/net_messages.h`; packed, little-endian. See also [networking-session.md](../analysis/networking-session.md).
There is no reader for these: no files exist.

Every message begins with u8 type, u8 sub. Several messages of type 0 and 1 can stand one after the other in a packet (`NetRace::OnReceive`);
each has a fixed length. Type 0 goes to `NetRace::OnMessage` 0x482ce0, type 1 to `Player::HandleMessage` 0x491490 of the sender, type 2 to `NetSession`.

| Type/sub | Struct | Bytes | Fields after type and sub |
|---|---|---|---|
| 0/0 | `MsgState` | 10 | u32 id, i32 state (4 = loading) |
| 0/1 | `MsgPlayerInfo` | 0x27 | u8 carModel, u8 automaticGears, u32 id, u8 nationality, char name[30] |
| 0/2 | `MsgStartTimes` | 0x27 | u8 count, u32 ids[6], u16 delays[6] (ms, at most 300) |
| 0/3 | `MsgGridSlot` | 7 | u32 id, u8 slot (from 1; 0 = any) |
| 0/4 | `MsgClock` | 4 | s16 offset (ms, -300..300) |
| 0/5 | `MsgName` | 11 | char name[8], u8 0. In truth a random challenge |
| 0/6 | `MsgChatLine` | 0x4f | u32 id, char text[0x49]. In truth the answer to the challenge (product key test), not chat |
| 1/0 | `MsgCarState` | 0x5e | `CarStateData` (0x57 bytes, [recorder.md](recorder.md)), u8 remoteMask, i32 ghostTime |
| 1/1 | `MsgCarFix` | 0x18 | i32 time, 16 bytes of wear and damage, s16 clockOffset (ms) |
| 1/2 | `MsgStage` | 11 | u8 stage (the number of the split), i32 time (ms), float maxSpeed |
| 1/3 | `MsgSetup` | 8 | u8 setup[5], u8 value (not 0 = repair the body) |
| 1/4 | `MsgByte` | 3 | u8 loading progress |
| 2/0 | `SettingsMessage` | 0x16 | i32 rally (index in `g_rallyTable`), ghostMode, damage, cars, kickoutTime |

- 1/0 goes out every 100 ms. Once a second 1/1 is glued to it (0x76 bytes). The fields `extended` and `unk5f` of `MsgCarState` are nothing but the type and
  sub bytes of this 1/1.
- The settings without type and sub (0x14 bytes) are also the application data of the DirectPlay session, for those who join later.
- Sent by `SendState` 0x482fe0, `SendStartTimes` 0x483c10, `HostSendSettings` 0x485400, `ResendSettings` 0x485610.

## Dangers

The receiver trusts everything: the rally index, the split number (index into `splitTimes`), the text without NUL (`strcpy`), and message lengths are not
checked. A message with an unknown sub ends the packet. A port must check all of these.
