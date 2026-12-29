# Network messages

From the source only: nothing was recorded. Transport: DirectPlay 8, port 0x7274, at most 6 players, connect version 0x10002.
Structs: `include/net_messages.h`; packed, little-endian.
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
| 0/5 | `MsgKeyChallenge` | 11 | char challenge[8] (random letters of the host for the product key test), u8 0 |
| 0/6 | `MsgKeyResponse` | 0x4f | u32 id, char response[0x49]: the answer to 0/5 |
| 1/0 | `MsgCarState` | 0x5e | `CarStateData` (0x57 bytes, [recorder.md](recorder.md)), u8 remoteMask, i32 ghostTime |
| 1/1 | `MsgCarWear` | 0x18 | i32 time, 16 bytes of wear and damage, s16 clockOffset (ms) |
| 1/2 | `MsgSplit` | 11 | u8 split (from 0), i32 time (ms), float maxSpeed |
| 1/3 | `MsgSetup` | 8 | u8 setup[5], u8 repairBody |
| 1/4 | `MsgLoadProgress` | 3 | u8 progress |
| 2/0 | `SettingsMessage` | 0x16 | i32 rally (index in `g_rallyTable`), ghostMode, damage, cars, kickoutTime |

- 1/0 goes out every 100 ms. Once a second 1/1 is glued to it (0x76 bytes). The fields `wearType` and `wearSub` of `MsgCarState` are nothing but the type and
  sub bytes of this 1/1.
- Lengths: a message of type 0 or 1 must be there whole; a packet of one byte is ignored, but a rest of one byte behind another message is not: its sub byte is read from behind the packet. The receiver goes on after each message by the length in the table. A type 2 message
  is always alone in its packet, and every sub is taken as 2/0.
- `time` is that of the sender's race, ms. The damage of a 1/1 is taken only if it is newer than the last one; the clockOffset always. The 16 bytes of a 1/1, each 0..1 times 255: brakes[4], wheels[4], steering[4],
  engine, body, drive shaft, gearbox.
- 1/2: the time is stored as split number `split` + 1 of the player. `remoteMask` and `ghostTime`: [recorder.md](recorder.md).
- The settings without type and sub (0x14 bytes) are also the application data of the DirectPlay session, for those who join later.
- Sent by `SendState` 0x482fe0, `SendStartTimes` 0x483c10, `HostSendSettings` 0x485400, `ResendSettings` 0x485610.

## Dangers

The receiver trusts everything: the rally index, the split number (index into `splitTimes`), the text without NUL (`strcpy`), and message lengths are not
checked. A message with an unknown sub ends the packet.
