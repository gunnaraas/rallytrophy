# Attempt history: src/net_session.cpp (formerly src/unk_4843e0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x484e70 `HRESULT T_56b0b8::OnLobbyMessage(DWORD type, void* message)`

Each branch has its own size/valueType locals (the host one inside its `if`, which lets VC6 keep the tested
device address for the call); the rally info is indexed like OnPeerMessage's copy.
Old history:
Was: NONMATCHING: built 400 vs orig 417 bytes: VC6 allocates registers differently (message pointer/ebx order, wcscpy arg regs, rally-info copy pipeline); tried temps, entry pointer, store order
2026-12-06 (rung 10, ~60 compiles): exact. Plain DAT_004fe7c0[rally].info[k] fixed the rally copy (408/225); the host
call had been tail-merged with the non-host one (`call [edx+0x40]`): branch-scoped size/valueType locals and
settings->deviceAddresses[0] read in the test and the call give the original's ecx test/mov eax,ecx and no merge.
Evidence: ev_095ffe785c74068aa82ae19ebf68dd5d1ceb7e2c287d0ff10ac3637b492a46f9

## 0x485020 `HRESULT T_56b0b8::Start()`

Was: NONMATCHING: built 939 vs orig 944 bytes: original keeps a zero in ebp (push ebp/cmp ebp) and has two dead zero stores to the settings block; locals layout/ordering of struct inits differs
2026-12-04: deviceAddress/hostAddress = 0 after m_lobbied = 0 gives the ebp zero and dead stores; result = SetPeerInfo() directly fixed the size (939 -> 944 exact, 440 -> 260 differing); remaining: ls/ss store order.
2026-12-05: exact. hostAddress zeroed before deviceAddress; playerName before hostAddress; maxPlayers/sessionName before ss.rally; deviceAddressCount = 1 before memset(&info) (imm store, not the edi 1); pending arm as `if (hr == PENDING) hr = 0; return hr;` (two-return forms all became sete/dec/and); delete[].
Evidence: ev_5e1b51e2b6264b98a6ffab61f5ea16e1a79cc405cd1f8495a0388a700751e0c2

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x4844b0: "num threads: %i", "sysbuf size: %i", "setcaps: %s"
- 0x484680: "connecting to: %s  (%i)", "host at: %i"
- 0x484a90: name
- 0x484bc0: "Connect failed"
- 0x485020: "Connecting", "Failed to create device address: %s", "Failed to set service provider: %s", "create host port", "Failed to set port: %s", "create host address", "Failed to create host address: %s", "Failed to set service provider: %s", "Failed to set ip address: %s", "Failed to set port: %s", "Hosting...", "failed", "hosting ok", "Connecting host...", "connect hr: %s", "invalid device address", "invalid application", "host rejected connection", "invalid flags", "invalid instance", "invalid host address", "invalid interface", "no connection", "invalid password", "not host", "session full", "pending...", DXErrorString, "unknown error code %x", "nothost %x", "invalid flags %x", "Pending", "Pending", "Connection OK.", "ConnectResult: %s"
- 0x485400: "update session settings", "hr: %s"

The results of SetSPCaps and SetApplicationDesc are only logged. Start 0x485020: the error switch is 1.00's, twelve codes and the default with four calls.
DXErrorString (0x49e390 in 1.00) is declared in the file, as in net_race.cpp.

## Notes moved from the source (2027-01-01)

### NetSession::NetSession 0x4843e0

```
// The store to the volatile m_joined pins the scheduling boundary before the first string copy.
// Assembly: ev_e7edf0c1386c788396302f812d79cb68be449215a9f3002adddd2dfbabb39df6
// Pseudocode: ev_1afaf7da59c895b3f9bed067f57010ad1a993c52ce4efac8acc63aa16cd3d8f5
```

### NetSession::OnPeerMessage 0x484bc0

```
// The volatile m_joined store keeps the target's TERMINATE_SESSION store order,
// including the saved-EDI pop between the joined and result writes.
```

### NetSession::OnLobbyMessage

```
// Each branch has its own size/valueType locals (the host one inside its `if`); read settings->deviceAddresses[0] in
// the test and the call. The rally info is indexed as plain g_rallyTable[rally].info[k], like OnPeerMessage's copy.
```

### NetSession::Start 0x485020

```
// Store order: hostAddress, deviceAddress; playerName before hostAddress; maxPlayers/sessionName before ss.rally.
// deviceAddressCount = 1 before memset(&info); pending arm is `if (hr == PENDING) hr = 0; return hr;`; delete[].
```
