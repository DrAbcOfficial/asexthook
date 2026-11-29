# `ASExtHook`: Plugin to extend Sven Co-op script <img align="right" src="./assets/logo.png" width="140" height="140" alt="ASExtHook" />

[![License: GPL v3](https://img.shields.io/github/license/hzqst/asexthook)](https://www.gnu.org/licenses/gpl-3.0)
[![Build](https://img.shields.io/github/actions/workflow/status/hzqst/asexthook/build.yml?branch=main)](https://github.com/hzqst/asexthook/actions)
[![Release](https://img.shields.io/github/v/release/hzqst/asexthook)](https://github.com/hzqst/asexthook/releases)
[![Download](https://img.shields.io/github/downloads/hzqst/asexthook/total)](https://github.com/hzqst/asexthook/releases)
[![Commit](https://img.shields.io/github/last-commit/hzqst/asexthook)](https://github.com/hzqst/asexthook)

`ASExtHook` is a Metamod plugin used to extend the Sven Co-op AngelScripts scripting system.

Using this plugin makes it easy to perform operations that were previously exceptionally difficult, such as hooking whether a monster is dead or not.

Auto-generated HTML documentation for the Sven Co-op AsExtHook Angelscript API is available [Here](https://drabcofficial.github.io/asexthook/)

Used HTML Generator [Here](https://github.com/sven-coop/sven-coop.github.io)

---

<!-- vscode-markdown-toc -->
* 1. [Install](#Install)
* 2. [Build](#Build)
* 3. [Document](#Document)
	* 3.1. [Current Expansion Property](#CurrentExpansionProperty)
	* 3.2. [Current Expansion Objects](#CurrentExpansionObjects)
	* 3.3. [Current Expansion Methods](#CurrentExpansionMethods)
	* 3.4. [Expansion Method Examples](#ExpansionMethodExamples)
	* 3.5. [3.5 Expansion CVar](#ExpansionCVar)
	* 3.6. [Current Expansion Hooks](#CurrentExpansionHooks)
		* 3.6.1. [EntitySpawn](#EntitySpawn)
		* 3.6.2. [IRelationship](#IRelationship)
		* 3.6.3. [MonsterSpawn](#MonsterSpawn)
		* 3.6.4. [MonsterTraceAttack](#MonsterTraceAttack)
		* 3.6.5. [BreakableKilled](#BreakableKilled)
		* 3.6.6. [BreakableTakeDamage](#BreakableTakeDamage)
		* 3.6.7. [BreakableTraceAttack](#BreakableTraceAttack)
		* 3.6.8. [PlayerPostTakeDamage](#PlayerPostTakeDamage)
		* 3.6.9. [PlayerTakeHealth](#PlayerTakeHealth)
		* 3.6.10. [PlayerCallMedic](#PlayerCallMedic)
		* 3.6.11. [PlayerCallGrenade](#PlayerCallGrenade)
		* 3.6.12. [PlayerUserInfoChanged](#PlayerUserInfoChanged)
		* 3.6.13. [PlayerAddToFullPack](#PlayerAddToFullPack)
		* 3.6.14. [GrappleGetMonsterType](#GrappleGetMonsterType)

<!-- vscode-markdown-toc-config
	numbering=true
	autoSave=true
	/vscode-markdown-toc-config -->
<!-- /vscode-markdown-toc -->

---

##  1. <a name='Install'></a>Install

1. Stop the Sven Co-op server and download a complete package from
   [Releases](https://github.com/hzqst/asexthook/releases), or a development
   artifact from [Actions](https://github.com/hzqst/asexthook/actions/workflows/build.yml).
   Packages contain matching x86 or x64 builds of Metamod, ASExt and ASExtHook
   (x86 packages also include ASExt and ASExtHook gamedata; x64 builds use native
   `GoldSrcExt` interfaces instead of gamedata). Extract and merge `build/addons/`
   into `svencoop/addons/`.
2. Configure `svencoop/liblist.gam` to use the per-architecture Metamod binary:
   `gamedll "addons/metamod/dlls/win32/metamod.dll"` (Windows x86),
   `gamedll "addons/metamod/dlls/win64/metamod.dll"` (Windows x64),
   `gamedll_linux "addons/metamod/dlls/linux/metamod.so"` (Linux i386), or
   `gamedll_linux "addons/metamod/dlls/linux64/metamod.so"` (Linux x86_64).
3. Merge the lines for your platform from `addons/metamod/plugins.ini.example`
   into the existing `addons/metamod/plugins.ini`, loading ASExt before ASExtHook.
   Preserve existing plugin entries and server configuration.
4. SQLite support (`CSQLite`, `CSQLGrid`, `CSQLItem`) has been extracted into the
   standalone plugin [`metamod-svencoop/assqlite`](https://github.com/metamod-svencoop/assqlite).
5. Start the server and check `meta list` and the Metamod log for successful
   ASExt/ASExtHook initialization. Compatible ASExt/ASExtHook gamedata (x86) or
   `GoldSrcExt` interfaces (x64) and game binaries are required. Restart the server
   when replacing native libraries.

The `examples/` files are reference snippets, not automatically enabled plugins.
API HTML documentation is included under `docs/`.

---

##  2. <a name='Build'></a>Build

Requirements: Git, CMake 3.21+, Python 3.8+ (3.12 for repository tests), internet
access for the first dependency/gamedata download, and a 32-bit or 64-bit toolchain.
Windows requires Visual Studio 2022 with Desktop development with C++.
Linux requires GCC/G++ (plus `gcc-multilib g++-multilib` on Ubuntu for x86 builds).

```sh
git clone --recursive https://github.com/hzqst/asexthook.git
cd asexthook
git submodule update --init --recursive
```

Windows (PowerShell or a developer command prompt):

```sh
# x86 (32-bit)
cmake -S . -B build/x86/Release -A Win32
cmake --build build/x86/Release --config Release --parallel 4
ctest --test-dir build/x86/Release -C Release --output-on-failure
cmake --install build/x86/Release --config Release
python scripts/package.py --config Release --platform windows --arch x86

# x64 (64-bit)
cmake -S . -B build/x64/Release -A x64 -DMMFG_SYNC_GAMEDATA=OFF
cmake --build build/x64/Release --config Release --parallel 4
ctest --test-dir build/x64/Release -C Release --output-on-failure
cmake --install build/x64/Release --config Release
python scripts/package.py --config Release --platform windows --arch x64
```

Linux:

```sh
# x86 (32-bit)
cmake -S . -B build/x86/Release -DCMAKE_BUILD_TYPE=Release
cmake --build build/x86/Release --parallel 4
ctest --test-dir build/x86/Release --output-on-failure
cmake --install build/x86/Release
python3 scripts/package.py --config Release --platform linux --arch x86

# x64 (64-bit)
cmake -S . -B build/x64/Release -DMETAMOD_64BIT=ON -DCMAKE_BUILD_TYPE=Release -DMMFG_SYNC_GAMEDATA=OFF
cmake --build build/x64/Release --parallel 4
ctest --test-dir build/x64/Release --output-on-failure
cmake --install build/x64/Release
python3 scripts/package.py --config Release --platform linux --arch x64
```

For Debug, replace every `Release` with `Debug`. Use a separate build tree for
each configuration, platform, and architecture. The default installation is
`install/<arch>/<Config>`; an explicit `CMAKE_INSTALL_PREFIX` or
`cmake --install --prefix` overrides it.
The packaging script uses the default prefix and writes to `build/packages/`.
Pass `--prefix` and `--build-dir` to the packaging script when using custom trees
(for example, separate Windows and WSL builds in the same checkout).
Visual Studio solutions are generated by CMake inside the build tree.

Metamod and ASExt build from the pinned submodules (Metamod 5:18). Public SDK targets supply
Metamod/HLSDK and the customized AngelScript headers. Transitive dependencies use
recursive submodules or pinned FetchContent revisions (`HLND2T/GoldSrcExt` provides the
64-bit native server hook contract). Upstream `*_SOURCE_PATH`
variables can select local dependency clones. On x86, ASExt and ASExtHook download, validate
and install their own gamedata; `MMFG_SYNC_GAMEDATA=OFF` requires previously populated
build trees, and x86 packaging validates both catalogs against their consumer manifests.

### Private game symbols and native extension hooks

On x64 (and on x86 servers that expose `GoldSrcExt`), ASExtHook registers its 11 server
hooks through the native `CreateInterface` contract `ISvenCoopEntityHooksExt`
(`SvenCoopServerExt_EntityHooks_001`) provided by `SvenCoopSDK`, without requiring byte
signatures, inline binary patching, or gamedata.

On legacy 32-bit Sven Co-op servers without `ISvenCoopEntityHooksExt`, ASExtHook falls back
to resolving all 11 server hook targets through Metamod's gamedata API,
following the FallGuys consumer manifest workflow. The x86 build selects Windows/Linux
records for `svencoop-8948` and `svencoop-10257` using
[`scripts/manifests/asexthook.json`](scripts/manifests/asexthook.json), and installs
the catalog to `addons/metamod/gamedata/asexthook/`.

As of 2026-10-23, all 11 consumer aliases are published for both versions on
Windows/Linux. [GoldSrc_VibeSignatures PR #396](https://github.com/HLND2T/GoldSrc_VibeSignatures/pull/396)
provides the records requested in [TODO #395](https://github.com/HLND2T/GoldSrc_VibeSignatures/issues/395).
[Upstream implementation and ABI evidence](https://github.com/HLND2T/GoldSrc_VibeSignatures/blob/main/memory/locators/ASExtHook%20server%20functions.md)
documents the inherited targets and platform calling conventions. Normal x86 builds
download the catalogs and validate coverage. On x86 without `ISvenCoopEntityHooksExt`,
the plugin refuses to attach without a complete, matching catalog; there is no byte
signature or entity-vtable lookup fallback.

| Published alias | Previous address source |
| --- | --- |
| `GrappleGetMonsterType` | Windows/Linux byte signature |
| `ApacheTraceAttack` | `monster_apache` → `TraceAttack` |
| `OspreyTraceAttack` | `monster_osprey` → `TraceAttack` |
| `TurretTraceAttack` | `monster_turret` → `TraceAttack` |
| `BreakableTraceAttack` | `func_breakable` → `TraceAttack` |
| `BreakableTakeDamage` | `func_breakable` → `TakeDamage` |
| `BreakableKilled` | `func_breakable` → `Killed` |
| `BaseMonsterTraceAttack` | `monster_bloater` → `TraceAttack` |
| `PlayerPostTakeDamage` | `player` → `TakeDamage` (post describes the script callback) |
| `PlayerTakeHealth` | `player` → `TakeHealth` |
| `IRelationship` | `player` → `IRelationship` |

The obsolete `SendScoreInfo` and `BaseMonsterTakeDamage` (`MonsterPostTakeDamage`) hooks
have been retired and removed, and SQLite support has been moved to
[`metamod-svencoop/assqlite`](https://github.com/metamod-svencoop/assqlite). ASExt's
existing private-symbol manifest is maintained in its submodule. ASExt API imports use
public exports.

Runtime verification on 2026-10-23 used Windows x86 Debug, Sven Co-op 5.26 / engine
build 10257, and the `crossfire` listen server. All 11 targets were resolved and
installed, then triggered through real game entities with AngelScript callbacks.
TraceAttack direction/damage/type, original-function returns, health-amount
modification, relationship-result overrides, and Grapple weapon collision callbacks
were checked. The temporary test deployment and script plugin list were restored
afterward. This does not establish gameplay coverage for Linux or build 8948.

### Development checks

```sh
python -m unittest discover -s tests -p "test_*.py" -v
python -m pip install clang-format==23.1.3
cmake -S . -B build/format -DFORMAT_VALIDATION_ONLY=ON
cmake --build build/format --target format-check
# Apply the shared style:
cmake --build build/format --target format
```

The ABI smoke test loads the actual plugin and ASExt dependency, resolves all
SDK-required ASExt exports, and checks plugin exports, SDK negotiation,
function tables, missing gamedata targets and dependency failures with a mock host. It does not execute
game address hooks or replace a test on a real Sven Co-op server.

### CI, releases and upstream updates

- Pushes and pull requests build the triggering source revision on Windows and
  Linux x86 in Debug/Release, run tests and formatting checks, and upload complete
  installation packages. Packages contain exact Git revisions in
  `build/dependencies.json` and dependency notices under `build/licenses/`.
- New tags build both platforms in Release and publish their packages. Release
  uploads can be retried by rerunning the workflow. No release tag is created as
  part of this repository migration.
- `update-upstream.yml` checks daily at 02:17 UTC or manually. It selects ASExt's
  latest published stable Release and Metamod's current `main`, validates the
  exact combination on both platforms, then atomically updates the default branch
  and creates an `asext-release-<release-id>` tag to trigger a release. A moved
  default branch defers the update; API/build failures do not publish.
- Automatic publication requires repository secret `UPSTREAM_UPDATE_TOKEN`, a
  token with Contents read/write permission and access allowed by branch/tag
  rules. Only the publication job receives it. No stable ASExt Release, an already
  handled Release, or a missing secret is a normal no-op. Remove the secret to
  disable automatic writes.

For manual updates, fetch and detach both submodules at the desired commits, run
`git submodule update --init --recursive`, then build and test both platforms
before committing their gitlinks. See [THIRD_PARTY.md](THIRD_PARTY.md) for licenses.

##  3. <a name='Document'></a>Document

###  3.1. <a name='CurrentExpansionProperty'></a>Current Expansion Property
 
|Class|Namespace|Object|
|---|---|---|
|CBinaryStringBuilder|\<Global\>|g_BinaryStringBuilder|

###  3.2. <a name='CurrentExpansionObjects'></a>Current Expansion Objects

```
class HealthInfo{
	CBaseEntity@ pEntity;
	float flHealth;
	int bitsDamageType;
	int health_cap;
}
```

---

###  3.3. <a name='CurrentExpansionMethods'></a>Current Expansion Methods

|Class|Method|Explian|
|---|---|---|
|CEngineFuncs|uint32 CRC32(const string& in szBuffer)|Caculate CRC32 for a string|
|CEngineFuncs|bool ClassMemcpy(?& in src, ?& in dst)|copy class, If src and dst are different type, return false. If not class ref, crash game.|
|---|---|---|
|CBinaryStringBuilder|More info click url👉|[CBinaryStringBuilder](https://drabcofficial.github.io/asexthook/CBinaryStringBuilder.htm)|


###  3.4. <a name='ExpansionMethodExamples'></a>Expansion Method Examples

[Example](https://github.com/hzqst/asexthook/tree/main/examples)


###  3.5. <a name='ExpansionCVar'></a>3.5 Expansion CVar

AngelScriptHookExt registers no cvar. `sv_fixgmr`, which looked up a model of the map's global model replacement file by its replacement in `SV_ModelIndex`, moved to the standalone Metamod plugin [FixGMR](https://github.com/metamod-svencoop/fixgmr) with the same cvar name and default. Install FixGMR to keep the fix.

###  3.6. <a name='CurrentExpansionHooks'></a>Current Expansion Hooks

---

####  3.6.1. <a name='EntitySpawn'></a>EntitySpawn

```
Hooks::Entity const uint32 EntitySpawn (CBaseEntity@ pEntity)
```

Call after original CBaseEntity::Spawn called.

StopMode: CALL_ALL

MapScript | Plugin

---

####  3.6.2. <a name='IRelationship'></a>IRelationship

```
Hooks::Entity const uint32 IRelationship (CBaseEntity@ pEntity, CBaseEntity@ pOther, bool param, int& out newValue)
```

Pre call before checking relation.

if newValue changed, will use new relationship.

StopMode: CALL_ALL

MapScript | Plugin

---

####  3.6.3. <a name='MonsterSpawn'></a>MonsterSpawn

```
Hooks::Monster const uint32 MonsterSpawn (CBaseMonster@ pMonster)
```

Call after who having FL_MONSTER entity CBaseEntity::Spawn called.

StopMode: CALL_ALL

MapScript | Plugin

---


####  3.6.6. <a name='MonsterTraceAttack'></a>MonsterTraceAttack

```
Hooks::Monster const uint32 MonsterTraceAttack (CBaseMonster@ pMonster, entvars_t@ pevAttacker, float flDamage, Vector vecDir, const TraceResult& in ptr, int bitDamageType)
```

Call before origin CBaseMonster::TraceAttack called.

StopMode: CALL_ALL

MapScript | Plugin

---


####  3.6.7. <a name='BreakableKilled'></a>BreakableKilled

```
Hooks::Entity const uint32 BreakableKilled (CBaseEntity@ pBreakable, entvars_t@ pevAttacker, int iGib)
```

Call before origin CBreakable::Die called.

StopMode: CALL_ALL

MapScript | Plugin

---

####  3.6.8. <a name='BreakableTakeDamage'></a>BreakableTakeDamage

```
Hooks::Entity const uint32 BreakableTakeDamage (DamageInfo@ info)
```

Call before origin CBreakable::TakeDamage called.

StopMode: CALL_ALL

MapScript | Plugin

---

####  3.6.9. <a name='BreakableTraceAttack'></a>BreakableTraceAttack

```
Hooks::Monster const uint32 MonsterTraceAttack (CBaseEntity@ pBreakable, entvars_t@ pevAttacker, float flDamage, Vector vecDir, const TraceResult& in ptr, int bitDamageType)
```

Call before origin CBreakable::TraceAttack called.

Notice that player died will call this hook, because player is monster too.

StopMode: CALL_ALL

MapScript | Plugin

---

####  3.6.10. <a name='PlayerPostTakeDamage'></a>PlayerPostTakeDamage

```
Hooks::Player const uint32 PlayerPostTakeDamage (DamageInfo@ info)
```

Call after origin CBasePlayer::TakeDamage called.

StopMode: CALL_ALL

MapScript | Plugin

---

####  3.6.11. <a name='PlayerTakeHealth'></a>PlayerTakeHealth

```
Hooks::Player const uint32 PlayerTakeHealth (HealthInfo@ info)
```

Call after origin CBasePlayer::TakeHealth called.

StopMode: CALL_ALL

MapScript | Plugin

---

####  3.6.12. <a name='PlayerCallMedic'></a>PlayerCallMedic

```
Hooks::Player const uint32 PlayerCallMedic (CBasePlayer@ pPlayer)
```

Call before "Medic!!!!"

StopMode: CALL_ALL

MapScript | Plugin


---

####  3.6.13. <a name='PlayerCallGrenade'></a>PlayerCallGrenade

```
Hooks::Player const uint32 PlayerCallGrenade (CBasePlayer@ pPlayer)
```

Call before "Take Cover!!!!"

StopMode: CALL_ALL

MapScript | Plugin

---

####  3.6.14. <a name='PlayerUserInfoChanged'></a>PlayerUserInfoChanged

```
Hooks::Player const uint32 PlayerUserInfoChanged (CBasePlayer@ pClient, string szInfoBuffer, uint&out uiFlag)
```

Call before player userinfo changed (e.g: name change)

will block original call if uiFlag not 0

StopMode: CALL_ALL

MapScript | Plugin

---

####  3.6.13. <a name='PlayerAddToFullPack'></a>PlayerAddToFullPack

```
Hooks::Player const uint32 PlayerAddToFullPack (entity_state_t@ state, int e, edict_t@ ent, edict_t@ host, int hostflags, int player, uint& out uiFlags)
```

Post call after `AddToFullPack` (migrated from FallGuys; also registers `entity_state_t` if not already registered).

StopMode: CALL_ALL

MapScript | Plugin

---

####  3.6.14. <a name='GrappleGetMonsterType'></a>GrappleGetMonsterType

```
Hooks::Weapon const uint32 GrappleGetMonsterType (CBaseEntity@ pThis, CBaseEntity@ pEntity, uint& out flag)
```

Pre call before Weapon Grapple checking monster type

No more hardcoded grapple, yay!

out return value:
|value|result|
|---|---|
|1|pull monster to player|
|2|pull player to monster|
|other|use default|

StopMode: CALL_ALL

MapScript | Plugin

---
