#pragma once

#include <GoldSrcExt/svencoop/server/entity_hooks_ext.h>

#include <osdep.h>

namespace asexthook_bridge
{

enum class BackendKind
{
    kNone,
    kHostNative,
    kLegacy32Bit,
};

struct EntityHooksSession
{
    goldsrcext::svencoop::ISvenCoopEntityHooksExt* host    = nullptr;
    BackendKind                                    backend = BackendKind::kNone;
    void*                                          opaque  = nullptr;
};

// Acquires ISvenCoopEntityHooksExt from the server DLL's CreateInterface factory
// when supported (HLND2T / SvenCoopSDK on both 32-bit and 64-bit), or falls back
// to the 32-bit gamedata + inline-hook bridge on original 32-bit Sven Co-op.
bool AcquireEntityHooksHost(DLHANDLE serverHandle, void* serverBase, EntityHooksSession* outSession);

// Installs underlying 32-bit inline hooks if running on the legacy backend.
// No-op on host-native servers where hook chains are already active.
bool ActivateEntityHooksHost(EntityHooksSession* session);

// Releases resources and removes any legacy inline hooks.
void ReleaseEntityHooksHost(EntityHooksSession* session);

const char* BackendKindName(BackendKind kind);

#if INTPTR_MAX == INT32_MAX
bool AcquireLegacyEntityHooksHost(void* serverBase, EntityHooksSession* outSession);
bool ActivateLegacyEntityHooksHost(EntityHooksSession* session);
void ReleaseLegacyEntityHooksHost(EntityHooksSession* session);
#endif

} // namespace asexthook_bridge
