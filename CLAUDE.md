# Coop Mode for X-Ray Monolith

## Project Goal

2-player cooperative mode (host + guest on separate PCs). Shared quests, stashes on host, host pulls guest between levels, guest has own inventory.

## Architecture Decision: "Coop = Single-like"

`IsGameTypeSingle()` returns `true` for coop (`eGameIDCoop`). This means:
- Object factory creates SP `CActor` + `CSE_ALifeCreatureActor` (not MP variants)
- All 400+ `Actor()` calls work unchanged — each PC has its own `g_actor` pointing to the local player
- ALife simulation runs on host, same as singleplayer
- SP UI (`CUIGameSP`) reused on both sides

Host does NOT use `psNET_direct_connect` — real DirectPlay server + self-connect via localhost. Guest connects via TCP/IP.

## Implementation Status

### Phase 0-1: COMPLETE (build succeeds as of 2026-03-28)

Game type registration + network connection path.

**Files created:**
- `src/xrGame/game_sv_coop.h/.cpp` — server game mode (ALife + guest actor spawn)
- `src/xrGame/game_cl_coop.h/.cpp` — client game mode (reuses SP UI)

**Files modified (16):**
- `gametype_chooser.h` — `+eGameIDCoop = u32(1) << 7`
- `clsid_game.h` — `+CLSID_SV_GAME_COOP`, `+CLSID_CL_GAME_COOP`
- `GamePersistent.cpp` — ParseStringToGameType/GameTypeToString + SP keybinds/tips for coop
- `game_base.cpp` — `+case eGameIDCoop` in getCLASS_ID()
- `object_factory_register.cpp` — `+add<game_sv_Coop>`, `+add<game_cl_Coop>`
- `alife_simulator.cpp` — R_ASSERT accepts "coop" alongside "single"
- `Level.h` — `IsGameTypeSingle()` returns true for eGameIDCoop
- `Actor_Network.cpp` — `Actor()` uses `IsGameTypeSingle()` instead of hard `eGameIDSingle`
- `Level_input.cpp` — `CURRENT_ENTITY()` macro uses `IsGameTypeSingle()`
- `Level_network.cpp` — anti-cheat skipped for coop
- `xrServer_Connect.cpp` — coop skips MP init (file transfers, auth)
- `game_sv_base.cpp` — coop skips GameSpy auth in GAME_EVENT_CREATE_PLAYER_STATE
- Both `.vcxproj` + `.vcxproj.filters` — new files added

### Phase 2: PENDING — "Guest walks and shoots"
- Verify guest actor spawns and is controllable
- Both players see each other move, can shoot
- Item pickup works for both

### Phase 3: PENDING — "World reacts to guest"
- AI targeting refactor (~35 places): `Actor()` → `IsActorObject(enemy)`
- ParentIsActor→Actor() anti-pattern in weapons (~40 sites) → use `smart_cast<CActor*>(H_Parent())`
- Monster special abilities (camera effectors) — need network-based effect routing

### Phase 4: PENDING — "Shared quests and stashes"
### Phase 5: PENDING — "Level transitions"

## Launch Commands

```
Host:  AnomalyDX11.exe -start "server(escape/coop/alife) client(localhost/name=Host)"
Guest: AnomalyDX11.exe -start "client(192.168.x.x/name=Guest)"
```

## Build

- Solution: `src/engine-vs2022.sln`
- Config: `DX11 | x64` (release) or `VerifiedDX11 | x64` (debug)
- VS2022 with MFC+ATL, toolset v143
- `git submodule update --init --recursive` before first build
- Output: `_build/_game/bin/`

## Key Engine Patterns

**Actor singleton:** `g_actor` in `Actor_Network.cpp:58`. Set on `net_Spawn` when LOCAL|ASPLAYER. Per-process on separate PCs — no conflict.

**Spawn:** `spawn_begin("actor")` → set flags → `spawn_end(E, clientID)` → M_SPAWN broadcast.

**Game type gate:** `IsGameTypeSingle()` in `Level.h` — returns true for both single AND coop. Central SP-vs-MP branch point.

**Object factory:** `IsGameTypeSingle() == true` → creates `CActor` (SP). `false` → creates `CActorMP` (MP).

**Ownership fix pattern:** Replace `if (ParentIsActor()) Actor()->X()` with `CActor* a = smart_cast<CActor*>(H_Parent()); if (a) a->X();`

## Key Files by Subsystem

**Networking:** `xrServer.h`, `NET_Server.h`, `NET_Client.h`, `xrMessages.h`, `Level_network.cpp`, `Level_network_messages.cpp`
**Actor:** `Actor.h`, `Actor_Network.cpp`, `actor_mp_client.h/.cpp`, `actor_mp_server.h/.cpp`
**Game modes:** `game_sv_coop.h/.cpp`, `game_sv_single.h/.cpp`, `game_sv_base.h/.cpp`, `game_cl_coop.h/.cpp`
**ALife:** `alife_simulator.cpp`, `alife_update_manager.cpp`, `alife_graph_registry.h` (has single `m_actor` pointer)
**Quests:** `GameTask.cpp`, `GametaskManager.cpp`, `PhraseScript.cpp`
**Inventory:** `Inventory.h/.cpp`, `InventoryOwner.cpp`, `InventoryBox.cpp`

## Language

Communicate in Russian.
