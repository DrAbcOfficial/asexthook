#include <extdll.h>
#include <meta_api.h>

#include "asext_api.h"
#include "angelscript_hooks.h"
#include "bridge/asexthook_bridge.h"
#include "extern_hook.h"
#include "utility.h"

namespace
{

using goldsrcext::HookHandle;
using goldsrcext::IHookChain;
using goldsrcext::kInvalidHookHandle;
using goldsrcext::svencoop::EntityTraceAttackKind;

asexthook_bridge::EntityHooksSession g_entityHooksSession;

HookHandle g_hTraceAttack         = kInvalidHookHandle;
HookHandle g_hBreakableTakeDamage = kInvalidHookHandle;
HookHandle g_hBreakableKilled     = kInvalidHookHandle;
HookHandle g_hPlayerTakeDamage    = kInvalidHookHandle;
HookHandle g_hPlayerTakeHealth    = kInvalidHookHandle;
HookHandle g_hEntityRelationship  = kInvalidHookHandle;
HookHandle g_hGrappleMonsterType  = kInvalidHookHandle;

#define CALL_ANGELSCRIPT(pfn, ...)                          \
    if (ASEXT_CallHook && g_AngelHook.pfn)                  \
    {                                                       \
        (*ASEXT_CallHook)(g_AngelHook.pfn, 0, __VA_ARGS__); \
    }

// Native frame aborts can unwind through both script dispatch and CallNext.
void OnTraceAttack(
    IHookChain<void, EntityTraceAttackKind, void*, edict_s*, entvars_s*, float, const float*, void*, int>* chain,
    void* /*userData*/,
    EntityTraceAttackKind kind,
    void*                 entity,
    edict_s*              entityEdict,
    entvars_s*            pevAttacker,
    float                 flDamage,
    const float*          vecDir,
    void*                 traceResult,
    int                   bitsDamageType)
{
    vec3_t dir(
        vecDir ? vecDir[0] : 0.0f,
        vecDir ? vecDir[1] : 0.0f,
        vecDir ? vecDir[2] : 0.0f);

    switch (kind)
    {
        case EntityTraceAttackKind::kBaseMonster:
            if (entityEdict && (entityEdict->v.flags & FL_MONSTER))
            {
                CALL_ANGELSCRIPT(pMonsterTraceAttack, entity, pevAttacker, flDamage, &dir, traceResult, bitsDamageType);
            }
            break;
        case EntityTraceAttackKind::kApache:
        case EntityTraceAttackKind::kOsprey:
        case EntityTraceAttackKind::kTurret:
            CALL_ANGELSCRIPT(pMonsterTraceAttack, entity, pevAttacker, flDamage, &dir, traceResult, bitsDamageType);
            break;
        case EntityTraceAttackKind::kBreakable:
            CALL_ANGELSCRIPT(pBreakableTraceAttack, entity, pevAttacker, flDamage, &dir, traceResult, bitsDamageType);
            break;
    }

    const float forwardedDir[3] = {dir.x, dir.y, dir.z};
    chain->CallNext(kind, entity, entityEdict, pevAttacker, flDamage, forwardedDir, traceResult, bitsDamageType);
}

int OnBreakableTakeDamage(
    IHookChain<int, void*, entvars_s*, entvars_s*, float, int>* chain,
    void* /*userData*/,
    void*      entity,
    entvars_s* pevInflictor,
    entvars_s* pevAttacker,
    float      flDamage,
    int        bitsDamageType)
{
    damageinfo_t dmg = {
        entity,
        GetEntVarsVTable(pevInflictor),
        GetEntVarsVTable(pevAttacker),
        flDamage,
        bitsDamageType};
    CALL_ANGELSCRIPT(pBreakableTakeDamage, &dmg);
    return chain->CallNext(entity, pevInflictor, pevAttacker, dmg.flDamage, dmg.bitsDamageType);
}

void OnBreakableKilled(
    IHookChain<void, void*, entvars_s*, int>* chain,
    void* /*userData*/,
    void*      entity,
    entvars_s* pevAttacker,
    int        iGib)
{
    CALL_ANGELSCRIPT(pBreakableKilled, entity, pevAttacker, iGib);
    chain->CallNext(entity, pevAttacker, iGib);
}

int OnPlayerTakeDamage(
    IHookChain<int, void*, entvars_s*, entvars_s*, float, int>* chain,
    void* /*userData*/,
    void*      player,
    entvars_s* pevInflictor,
    entvars_s* pevAttacker,
    float      flDamage,
    int        bitsDamageType)
{
    damageinfo_t dmg = {
        player,
        GetEntVarsVTable(pevInflictor),
        GetEntVarsVTable(pevAttacker),
        flDamage,
        bitsDamageType};
    const int result = chain->CallNext(player, pevInflictor, pevAttacker, dmg.flDamage, dmg.bitsDamageType);
    CALL_ANGELSCRIPT(pPlayerPostTakeDamage, &dmg);
    return result;
}

bool OnPlayerTakeHealth(
    IHookChain<bool, void*, float, int, int>* chain,
    void* /*userData*/,
    void* player,
    float flHealth,
    int   bitsDamageType,
    int   healthCap)
{
    healthinfo_t info = {
        player,
        flHealth,
        bitsDamageType,
        healthCap};
    CALL_ANGELSCRIPT(pPlayerTakeHealth, &info);
    return chain->CallNext(player, info.flHealth, info.bitsDamageType, info.health_cap);
}

int OnEntityRelationship(
    IHookChain<int, void*, void*, bool>* chain,
    void* /*userData*/,
    void* entity,
    void* other,
    bool  ignoreNoTarget)
{
    int iNewReturn = 114514;
    CALL_ANGELSCRIPT(pEntityIRelationship, entity, other, ignoreNoTarget, &iNewReturn);
    return iNewReturn == 114514 ? chain->CallNext(entity, other, ignoreNoTarget) : iNewReturn;
}

int OnGrappleGetMonsterType(
    IHookChain<int, void*, void*>* chain,
    void* /*userData*/,
    void* grapple,
    void* entity)
{
    int uiFlag = 0;
    CALL_ANGELSCRIPT(pGrappleCheckMonsterType, grapple, entity, &uiFlag);
    if (uiFlag >= 1 && uiFlag <= 2)
        return uiFlag;
    return chain->CallNext(grapple, entity);
}

#undef CALL_ANGELSCRIPT

} // namespace

bool ResolveEntityHooksHost()
{
    DLHANDLE serverHandle = gpMetaUtilFuncs->pfnGetGameDllHandle ? gpMetaUtilFuncs->pfnGetGameDllHandle() : nullptr;
    void*    serverBase   = gpMetaUtilFuncs->pfnGetGameDllBase ? gpMetaUtilFuncs->pfnGetGameDllBase() : nullptr;

    if (!asexthook_bridge::AcquireEntityHooksHost(serverHandle, serverBase, &g_entityHooksSession))
        return false;

    LOG_MESSAGE(PLID, "Entity hooks backend: %s", asexthook_bridge::BackendKindName(g_entityHooksSession.backend));
    return true;
}

bool InstallEntityHooks()
{
    if (!g_entityHooksSession.host)
        return false;

    if (g_hTraceAttack != kInvalidHookHandle)
        return true;

    if (!asexthook_bridge::ActivateEntityHooksHost(&g_entityHooksSession))
        return false;

    auto* host             = g_entityHooksSession.host;
    g_hTraceAttack         = host->RegisterTraceAttackHook(&OnTraceAttack, nullptr);
    g_hBreakableTakeDamage = host->RegisterBreakableTakeDamageHook(&OnBreakableTakeDamage, nullptr);
    g_hBreakableKilled     = host->RegisterBreakableKilledHook(&OnBreakableKilled, nullptr);
    g_hPlayerTakeDamage    = host->RegisterPlayerTakeDamageHook(&OnPlayerTakeDamage, nullptr);
    g_hPlayerTakeHealth    = host->RegisterPlayerTakeHealthHook(&OnPlayerTakeHealth, nullptr);
    g_hEntityRelationship  = host->RegisterEntityRelationshipHook(&OnEntityRelationship, nullptr);
    g_hGrappleMonsterType  = host->RegisterGrappleGetMonsterTypeHook(&OnGrappleGetMonsterType, nullptr);

    if (g_hTraceAttack == kInvalidHookHandle ||
        g_hBreakableTakeDamage == kInvalidHookHandle ||
        g_hBreakableKilled == kInvalidHookHandle ||
        g_hPlayerTakeDamage == kInvalidHookHandle ||
        g_hPlayerTakeHealth == kInvalidHookHandle ||
        g_hEntityRelationship == kInvalidHookHandle ||
        g_hGrappleMonsterType == kInvalidHookHandle)
    {
        LOG_ERROR(PLID, "Failed to register one or more entity hooks on %s backend", asexthook_bridge::BackendKindName(g_entityHooksSession.backend));
        UninstallEntityHooks();
        return false;
    }

    return true;
}

void UninstallEntityHooks()
{
    if (g_entityHooksSession.host)
    {
        auto* host = g_entityHooksSession.host;
        if (g_hTraceAttack != kInvalidHookHandle)
        {
            host->UnregisterTraceAttackHook(g_hTraceAttack);
            g_hTraceAttack = kInvalidHookHandle;
        }
        if (g_hBreakableTakeDamage != kInvalidHookHandle)
        {
            host->UnregisterBreakableTakeDamageHook(g_hBreakableTakeDamage);
            g_hBreakableTakeDamage = kInvalidHookHandle;
        }
        if (g_hBreakableKilled != kInvalidHookHandle)
        {
            host->UnregisterBreakableKilledHook(g_hBreakableKilled);
            g_hBreakableKilled = kInvalidHookHandle;
        }
        if (g_hPlayerTakeDamage != kInvalidHookHandle)
        {
            host->UnregisterPlayerTakeDamageHook(g_hPlayerTakeDamage);
            g_hPlayerTakeDamage = kInvalidHookHandle;
        }
        if (g_hPlayerTakeHealth != kInvalidHookHandle)
        {
            host->UnregisterPlayerTakeHealthHook(g_hPlayerTakeHealth);
            g_hPlayerTakeHealth = kInvalidHookHandle;
        }
        if (g_hEntityRelationship != kInvalidHookHandle)
        {
            host->UnregisterEntityRelationshipHook(g_hEntityRelationship);
            g_hEntityRelationship = kInvalidHookHandle;
        }
        if (g_hGrappleMonsterType != kInvalidHookHandle)
        {
            host->UnregisterGrappleGetMonsterTypeHook(g_hGrappleMonsterType);
            g_hGrappleMonsterType = kInvalidHookHandle;
        }
    }
}

void ReleaseEntityHooks()
{
    UninstallEntityHooks();
    asexthook_bridge::ReleaseEntityHooksHost(&g_entityHooksSession);
}
