#include <extdll.h>
#include <meta_api.h>

#include <GoldSrcExt/hook_chain_host.h>

#include <vector>

#include "asexthook_bridge.h"
#include "asext_api.h"
#include "signatures.h"
#include "utility.h"

namespace asexthook_bridge
{
namespace
{

using goldsrcext::CHookChainHost;
using goldsrcext::HookCallbackFn;
using goldsrcext::HookHandle;
using goldsrcext::svencoop::EntityTraceAttackKind;
using goldsrcext::svencoop::ISvenCoopEntityHooksExt;

using fnTraceAttack_t           = void(SC_SERVER_DECL*)(void*, SC_SERVER_DUMMYARG entvars_t*, float, Vector, TraceResult*, int);
using fnTakeDamage_t            = int(SC_SERVER_DECL*)(void*, SC_SERVER_DUMMYARG entvars_t*, entvars_t*, float, int);
using fnKilled_t                = void(SC_SERVER_DECL*)(void*, SC_SERVER_DUMMYARG entvars_t*, int);
using fnTakeHealth_t            = int(SC_SERVER_DECL*)(void*, SC_SERVER_DUMMYARG float, int, int);
using fnIRelationship_t         = int(SC_SERVER_DECL*)(void*, SC_SERVER_DUMMYARG void*, bool);
using fnGrappleGetMonsterType_t = int(SC_SERVER_DECL*)(void*, SC_SERVER_DUMMYARG void*);

#ifdef _WIN32
#    define ASEXTHOOK_PASS_ZERO_DUMMYARG 0,
#else
#    define ASEXTHOOK_PASS_ZERO_DUMMYARG
#endif

struct HookSlot
{
    const char* name            = nullptr;
    void*       pfnTarget       = nullptr;
    void*       pfnDetour       = nullptr;
    void*       pfnOriginalCall = nullptr;
    hook_t*     pHook           = nullptr;
};

class CLegacyEntityHooksExt final : public ISvenCoopEntityHooksExt
{
public:
    HookHandle RegisterTraceAttackHook(
        HookCallbackFn<void, EntityTraceAttackKind, void*, edict_s*, entvars_s*, float, const float*, void*, int> callback,
        void*                                                                                                     userData,
        std::int32_t                                                                                              altitude) noexcept override
    {
        return m_TraceAttackHooks.Register(callback, userData, altitude);
    }

    bool UnregisterTraceAttackHook(HookHandle handle) noexcept override
    {
        return m_TraceAttackHooks.Unregister(handle);
    }

    HookHandle RegisterBreakableTakeDamageHook(
        HookCallbackFn<int, void*, entvars_s*, entvars_s*, float, int> callback,
        void*                                                          userData,
        std::int32_t                                                   altitude) noexcept override
    {
        return m_BreakableTakeDamageHooks.Register(callback, userData, altitude);
    }

    bool UnregisterBreakableTakeDamageHook(HookHandle handle) noexcept override
    {
        return m_BreakableTakeDamageHooks.Unregister(handle);
    }

    HookHandle RegisterBreakableKilledHook(
        HookCallbackFn<void, void*, entvars_s*, int> callback,
        void*                                        userData,
        std::int32_t                                 altitude) noexcept override
    {
        return m_BreakableKilledHooks.Register(callback, userData, altitude);
    }

    bool UnregisterBreakableKilledHook(HookHandle handle) noexcept override
    {
        return m_BreakableKilledHooks.Unregister(handle);
    }

    HookHandle RegisterPlayerTakeDamageHook(
        HookCallbackFn<int, void*, entvars_s*, entvars_s*, float, int> callback,
        void*                                                          userData,
        std::int32_t                                                   altitude) noexcept override
    {
        return m_PlayerTakeDamageHooks.Register(callback, userData, altitude);
    }

    bool UnregisterPlayerTakeDamageHook(HookHandle handle) noexcept override
    {
        return m_PlayerTakeDamageHooks.Unregister(handle);
    }

    HookHandle RegisterPlayerTakeHealthHook(
        HookCallbackFn<bool, void*, float, int, int> callback,
        void*                                        userData,
        std::int32_t                                 altitude) noexcept override
    {
        return m_PlayerTakeHealthHooks.Register(callback, userData, altitude);
    }

    bool UnregisterPlayerTakeHealthHook(HookHandle handle) noexcept override
    {
        return m_PlayerTakeHealthHooks.Unregister(handle);
    }

    HookHandle RegisterEntityRelationshipHook(
        HookCallbackFn<int, void*, void*, bool> callback,
        void*                                   userData,
        std::int32_t                            altitude) noexcept override
    {
        return m_EntityRelationshipHooks.Register(callback, userData, altitude);
    }

    bool UnregisterEntityRelationshipHook(HookHandle handle) noexcept override
    {
        return m_EntityRelationshipHooks.Unregister(handle);
    }

    HookHandle RegisterGrappleGetMonsterTypeHook(
        HookCallbackFn<int, void*, void*> callback,
        void*                             userData,
        std::int32_t                      altitude) noexcept override
    {
        return m_GrappleGetMonsterTypeHooks.Register(callback, userData, altitude);
    }

    bool UnregisterGrappleGetMonsterTypeHook(HookHandle handle) noexcept override
    {
        return m_GrappleGetMonsterTypeHooks.Unregister(handle);
    }

    HookHandle RegisterMonsterTakeDamageHook(
        HookCallbackFn<int, goldsrcext::svencoop::MonsterTakeDamageKind, void*, edict_s*, entvars_s*, entvars_s*, float, int>,
        void*,
        std::int32_t) noexcept override
    {
        return goldsrcext::kInvalidHookHandle;
    }

    bool UnregisterMonsterTakeDamageHook(HookHandle) noexcept override { return false; }

    HookHandle RegisterFireBulletsHook(
        HookCallbackFn<void, void*, edict_s*, std::uint32_t, const float*, const float*, const float*, float, int, int, int, entvars_s*, int>,
        void*,
        std::int32_t) noexcept override
    {
        return goldsrcext::kInvalidHookHandle;
    }

    bool UnregisterFireBulletsHook(HookHandle) noexcept override { return false; }

    HookHandle RegisterMonsterGetScheduleOfTypeHook(
        HookCallbackFn<void*, goldsrcext::svencoop::MonsterScheduleKind, void*, edict_s*, int>,
        void*,
        std::int32_t) noexcept override
    {
        return goldsrcext::kInvalidHookHandle;
    }

    bool UnregisterMonsterGetScheduleOfTypeHook(HookHandle) noexcept override { return false; }

    HookHandle RegisterPlayerAmmoAddHook(
        HookCallbackFn<bool, void*, edict_s*, void*, edict_s*>,
        void*,
        std::int32_t) noexcept override
    {
        return goldsrcext::kInvalidHookHandle;
    }

    bool UnregisterPlayerAmmoAddHook(HookHandle) noexcept override { return false; }

    void ClearHooks() noexcept
    {
        m_TraceAttackHooks.Clear();
        m_BreakableTakeDamageHooks.Clear();
        m_BreakableKilledHooks.Clear();
        m_PlayerTakeDamageHooks.Clear();
        m_PlayerTakeHealthHooks.Clear();
        m_EntityRelationshipHooks.Clear();
        m_GrappleGetMonsterTypeHooks.Clear();
    }

    CHookChainHost<void, EntityTraceAttackKind, void*, edict_s*, entvars_s*, float, const float*, void*, int> m_TraceAttackHooks;
    CHookChainHost<int, void*, entvars_s*, entvars_s*, float, int>                                            m_BreakableTakeDamageHooks;
    CHookChainHost<void, void*, entvars_s*, int>                                                              m_BreakableKilledHooks;
    CHookChainHost<int, void*, entvars_s*, entvars_s*, float, int>                                            m_PlayerTakeDamageHooks;
    CHookChainHost<bool, void*, float, int, int>                                                              m_PlayerTakeHealthHooks;
    CHookChainHost<int, void*, void*, bool>                                                                   m_EntityRelationshipHooks;
    CHookChainHost<int, void*, void*>                                                                         m_GrappleGetMonsterTypeHooks;
};

CLegacyEntityHooksExt g_legacyHost;

struct LegacySlots
{
    HookSlot GrappleGetMonsterType;
    HookSlot ApacheTraceAttack;
    HookSlot OspreyTraceAttack;
    HookSlot TurretTraceAttack;
    HookSlot BreakableTraceAttack;
    HookSlot BreakableTakeDamage;
    HookSlot BreakableKilled;
    HookSlot BaseMonsterTraceAttack;
    HookSlot PlayerPostTakeDamage;
    HookSlot PlayerTakeHealth;
    HookSlot IRelationship;
};

LegacySlots g_slots;
bool        g_hooksInstalled = false;

static void DispatchTraceAttack(EntityTraceAttackKind kind, HookSlot& slot, void* pThis, entvars_t* pevAttacker, float flDamage, vec3_t vecDir, TraceResult* ptr, int bitsDamageType)
{
    const float dir[3] = {vecDir.x, vecDir.y, vecDir.z};
    g_legacyHost.m_TraceAttackHooks.InvokeWithOriginal(
        [](EntityTraceAttackKind k, void* ent, edict_s*, entvars_s* attacker, float dmg, const float* d, void* tr, int bits) {
            HookSlot* targetSlot = nullptr;
            switch (k)
            {
                case EntityTraceAttackKind::kBaseMonster:
                    targetSlot = &g_slots.BaseMonsterTraceAttack;
                    break;
                case EntityTraceAttackKind::kApache:
                    targetSlot = &g_slots.ApacheTraceAttack;
                    break;
                case EntityTraceAttackKind::kOsprey:
                    targetSlot = &g_slots.OspreyTraceAttack;
                    break;
                case EntityTraceAttackKind::kTurret:
                    targetSlot = &g_slots.TurretTraceAttack;
                    break;
                case EntityTraceAttackKind::kBreakable:
                    targetSlot = &g_slots.BreakableTraceAttack;
                    break;
            }
            if (targetSlot && targetSlot->pfnOriginalCall)
            {
                auto fn = reinterpret_cast<fnTraceAttack_t>(targetSlot->pfnOriginalCall);
                fn(ent, ASEXTHOOK_PASS_ZERO_DUMMYARG attacker, dmg, Vector(d[0], d[1], d[2]), static_cast<TraceResult*>(tr), bits);
            }
        },
        kind,
        pThis,
        PrivateToEdict(pThis),
        pevAttacker,
        flDamage,
        dir,
        ptr,
        bitsDamageType);
    (void)slot;
}

static void SC_SERVER_DECL Detour_BaseMonsterTraceAttack(void* pThis, SC_SERVER_DUMMYARG entvars_t* pevAttacker, float flDamage, vec3_t vecDir, TraceResult* ptr, int bitsDamageType)
{
    DispatchTraceAttack(EntityTraceAttackKind::kBaseMonster, g_slots.BaseMonsterTraceAttack, pThis, pevAttacker, flDamage, vecDir, ptr, bitsDamageType);
}

static void SC_SERVER_DECL Detour_ApacheTraceAttack(void* pThis, SC_SERVER_DUMMYARG entvars_t* pevAttacker, float flDamage, vec3_t vecDir, TraceResult* ptr, int bitsDamageType)
{
    DispatchTraceAttack(EntityTraceAttackKind::kApache, g_slots.ApacheTraceAttack, pThis, pevAttacker, flDamage, vecDir, ptr, bitsDamageType);
}

static void SC_SERVER_DECL Detour_OspreyTraceAttack(void* pThis, SC_SERVER_DUMMYARG entvars_t* pevAttacker, float flDamage, vec3_t vecDir, TraceResult* ptr, int bitsDamageType)
{
    DispatchTraceAttack(EntityTraceAttackKind::kOsprey, g_slots.OspreyTraceAttack, pThis, pevAttacker, flDamage, vecDir, ptr, bitsDamageType);
}

static void SC_SERVER_DECL Detour_TurretTraceAttack(void* pThis, SC_SERVER_DUMMYARG entvars_t* pevAttacker, float flDamage, vec3_t vecDir, TraceResult* ptr, int bitsDamageType)
{
    DispatchTraceAttack(EntityTraceAttackKind::kTurret, g_slots.TurretTraceAttack, pThis, pevAttacker, flDamage, vecDir, ptr, bitsDamageType);
}

static void SC_SERVER_DECL Detour_BreakableTraceAttack(void* pThis, SC_SERVER_DUMMYARG entvars_t* pevAttacker, float flDamage, vec3_t vecDir, TraceResult* ptr, int bitsDamageType)
{
    DispatchTraceAttack(EntityTraceAttackKind::kBreakable, g_slots.BreakableTraceAttack, pThis, pevAttacker, flDamage, vecDir, ptr, bitsDamageType);
}

static int SC_SERVER_DECL Detour_BreakableTakeDamage(void* pThis, SC_SERVER_DUMMYARG entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType)
{
    return g_legacyHost.m_BreakableTakeDamageHooks.InvokeWithOriginal(
        [](void* ent, entvars_s* inflictor, entvars_s* attacker, float dmg, int bits) -> int {
            auto fn = reinterpret_cast<fnTakeDamage_t>(g_slots.BreakableTakeDamage.pfnOriginalCall);
            return fn ? fn(ent, ASEXTHOOK_PASS_ZERO_DUMMYARG inflictor, attacker, dmg, bits) : 0;
        },
        pThis,
        pevInflictor,
        pevAttacker,
        flDamage,
        bitsDamageType);
}

static void SC_SERVER_DECL Detour_BreakableKilled(void* pThis, SC_SERVER_DUMMYARG entvars_t* pevAttacker, int iGib)
{
    g_legacyHost.m_BreakableKilledHooks.InvokeWithOriginal(
        [](void* ent, entvars_s* attacker, int gib) {
            auto fn = reinterpret_cast<fnKilled_t>(g_slots.BreakableKilled.pfnOriginalCall);
            if (fn)
                fn(ent, ASEXTHOOK_PASS_ZERO_DUMMYARG attacker, gib);
        },
        pThis,
        pevAttacker,
        iGib);
}

static int SC_SERVER_DECL Detour_PlayerPostTakeDamage(void* pThis, SC_SERVER_DUMMYARG entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType)
{
    return g_legacyHost.m_PlayerTakeDamageHooks.InvokeWithOriginal(
        [](void* player, entvars_s* inflictor, entvars_s* attacker, float dmg, int bits) -> int {
            auto fn = reinterpret_cast<fnTakeDamage_t>(g_slots.PlayerPostTakeDamage.pfnOriginalCall);
            return fn ? fn(player, ASEXTHOOK_PASS_ZERO_DUMMYARG inflictor, attacker, dmg, bits) : 0;
        },
        pThis,
        pevInflictor,
        pevAttacker,
        flDamage,
        bitsDamageType);
}

static int SC_SERVER_DECL Detour_PlayerTakeHealth(void* pThis, SC_SERVER_DUMMYARG float flHealth, int bitsDamageType, int cap)
{
    const bool result = g_legacyHost.m_PlayerTakeHealthHooks.InvokeWithOriginal(
        [](void* player, float hp, int bits, int healthCap) -> bool {
            auto fn = reinterpret_cast<fnTakeHealth_t>(g_slots.PlayerTakeHealth.pfnOriginalCall);
            return fn ? (fn(player, ASEXTHOOK_PASS_ZERO_DUMMYARG hp, bits, healthCap) != 0) : false;
        },
        pThis,
        flHealth,
        bitsDamageType,
        cap);
    return result ? 1 : 0;
}

static int SC_SERVER_DECL Detour_IRelationship(void* pThis, SC_SERVER_DUMMYARG void* pOther, bool ignoreNoTarget)
{
    return g_legacyHost.m_EntityRelationshipHooks.InvokeWithOriginal(
        [](void* ent, void* other, bool ignore) -> int {
            auto fn = reinterpret_cast<fnIRelationship_t>(g_slots.IRelationship.pfnOriginalCall);
            return fn ? fn(ent, ASEXTHOOK_PASS_ZERO_DUMMYARG other, ignore) : 0;
        },
        pThis,
        pOther,
        ignoreNoTarget);
}

static int SC_SERVER_DECL Detour_GrappleGetMonsterType(void* pThis, SC_SERVER_DUMMYARG void* pEntity)
{
    return g_legacyHost.m_GrappleGetMonsterTypeHooks.InvokeWithOriginal(
        [](void* grapple, void* ent) -> int {
            auto fn = reinterpret_cast<fnGrappleGetMonsterType_t>(g_slots.GrappleGetMonsterType.pfnOriginalCall);
            return fn ? fn(grapple, ASEXTHOOK_PASS_ZERO_DUMMYARG ent) : 0;
        },
        pThis,
        pEntity);
}

void UninstallAllLegacySlots()
{
    HookSlot* slots[] = {
        &g_slots.GrappleGetMonsterType,
        &g_slots.ApacheTraceAttack,
        &g_slots.OspreyTraceAttack,
        &g_slots.TurretTraceAttack,
        &g_slots.BreakableTraceAttack,
        &g_slots.BreakableTakeDamage,
        &g_slots.BreakableKilled,
        &g_slots.BaseMonsterTraceAttack,
        &g_slots.PlayerPostTakeDamage,
        &g_slots.PlayerTakeHealth,
        &g_slots.IRelationship,
    };
    for (HookSlot* slot : slots)
    {
        if (slot->pHook)
        {
            gpMetaUtilFuncs->pfnUnHook(slot->pHook);
            slot->pHook = nullptr;
        }
        slot->pfnOriginalCall = nullptr;
    }
    g_hooksInstalled = false;
}

} // namespace

bool AcquireLegacyEntityHooksHost(void* serverBase, EntityHooksSession* outSession)
{
    g_slots = LegacySlots{};

    g_slots.GrappleGetMonsterType  = {GrappleGetMonsterType_GameSymbol, nullptr, reinterpret_cast<void*>(&Detour_GrappleGetMonsterType), nullptr, nullptr};
    g_slots.ApacheTraceAttack      = {ApacheTraceAttack_GameSymbol, nullptr, reinterpret_cast<void*>(&Detour_ApacheTraceAttack), nullptr, nullptr};
    g_slots.OspreyTraceAttack      = {OspreyTraceAttack_GameSymbol, nullptr, reinterpret_cast<void*>(&Detour_OspreyTraceAttack), nullptr, nullptr};
    g_slots.TurretTraceAttack      = {TurretTraceAttack_GameSymbol, nullptr, reinterpret_cast<void*>(&Detour_TurretTraceAttack), nullptr, nullptr};
    g_slots.BreakableTraceAttack   = {BreakableTraceAttack_GameSymbol, nullptr, reinterpret_cast<void*>(&Detour_BreakableTraceAttack), nullptr, nullptr};
    g_slots.BreakableTakeDamage    = {BreakableTakeDamage_GameSymbol, nullptr, reinterpret_cast<void*>(&Detour_BreakableTakeDamage), nullptr, nullptr};
    g_slots.BreakableKilled        = {BreakableKilled_GameSymbol, nullptr, reinterpret_cast<void*>(&Detour_BreakableKilled), nullptr, nullptr};
    g_slots.BaseMonsterTraceAttack = {BaseMonsterTraceAttack_GameSymbol, nullptr, reinterpret_cast<void*>(&Detour_BaseMonsterTraceAttack), nullptr, nullptr};
    g_slots.PlayerPostTakeDamage   = {PlayerPostTakeDamage_GameSymbol, nullptr, reinterpret_cast<void*>(&Detour_PlayerPostTakeDamage), nullptr, nullptr};
    g_slots.PlayerTakeHealth       = {PlayerTakeHealth_GameSymbol, nullptr, reinterpret_cast<void*>(&Detour_PlayerTakeHealth), nullptr, nullptr};
    g_slots.IRelationship          = {IRelationship_GameSymbol, nullptr, reinterpret_cast<void*>(&Detour_IRelationship), nullptr, nullptr};

    HookSlot* slots[] = {
        &g_slots.GrappleGetMonsterType,
        &g_slots.ApacheTraceAttack,
        &g_slots.OspreyTraceAttack,
        &g_slots.TurretTraceAttack,
        &g_slots.BreakableTraceAttack,
        &g_slots.BreakableTakeDamage,
        &g_slots.BreakableKilled,
        &g_slots.BaseMonsterTraceAttack,
        &g_slots.PlayerPostTakeDamage,
        &g_slots.PlayerTakeHealth,
        &g_slots.IRelationship,
    };

    for (HookSlot* slot : slots)
    {
        void*                          resolved = nullptr;
        const meta_gamesymbol_status_t status   = gpMetaUtilFuncs->pfnResolveGameSymbol(
            serverBase, slot->name, META_GAMESYMBOL_KIND_FUNCTION, &resolved);
        if (status != META_GAMESYMBOL_OK || !resolved)
        {
            LOG_ERROR(PLID,
                      "Failed to resolve %s from gamedata (%s)",
                      slot->name,
                      gpMetaUtilFuncs->pfnGetGameSymbolStatusString(status));
            return false;
        }
        slot->pfnTarget = resolved;
    }

    outSession->host    = &g_legacyHost;
    outSession->backend = BackendKind::kLegacy32Bit;
    outSession->opaque  = &g_legacyHost;
    return true;
}

bool ActivateLegacyEntityHooksHost(EntityHooksSession* /*session*/)
{
    if (g_hooksInstalled)
        return true;

    HookSlot* slots[] = {
        &g_slots.GrappleGetMonsterType,
        &g_slots.ApacheTraceAttack,
        &g_slots.OspreyTraceAttack,
        &g_slots.TurretTraceAttack,
        &g_slots.BreakableTraceAttack,
        &g_slots.BreakableTakeDamage,
        &g_slots.BreakableKilled,
        &g_slots.BaseMonsterTraceAttack,
        &g_slots.PlayerPostTakeDamage,
        &g_slots.PlayerTakeHealth,
        &g_slots.IRelationship,
    };

    for (HookSlot* slot : slots)
    {
        if (!slot->pfnTarget)
        {
            LOG_ERROR(PLID, "%s gamedata has not been resolved", slot->name);
            UninstallAllLegacySlots();
            return false;
        }
        slot->pfnOriginalCall = slot->pfnTarget;
        slot->pHook           = gpMetaUtilFuncs->pfnInlineHook(slot->pfnTarget, slot->pfnDetour, &slot->pfnOriginalCall, false);
        if (!slot->pHook)
        {
            LOG_ERROR(PLID, "Failed to install %s hook", slot->name);
            UninstallAllLegacySlots();
            return false;
        }
    }

    g_hooksInstalled = true;
    return true;
}

void ReleaseLegacyEntityHooksHost(EntityHooksSession* session)
{
    UninstallAllLegacySlots();
    g_legacyHost.ClearHooks();
    if (session)
        *session = EntityHooksSession{};
}

} // namespace asexthook_bridge
