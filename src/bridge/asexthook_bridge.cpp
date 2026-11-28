#include <extdll.h>
#include <meta_api.h>
#include <interface.h>

#include "asexthook_bridge.h"

namespace asexthook_bridge
{

const char* BackendKindName(BackendKind kind)
{
    switch (kind)
    {
        case BackendKind::kHostNative:
            return "host-native";
        case BackendKind::kLegacy32Bit:
            return "legacy-32bit";
        default:
            return "none";
    }
}

bool AcquireEntityHooksHost(DLHANDLE serverHandle, void* serverBase, EntityHooksSession* outSession)
{
    if (!outSession)
        return false;

    *outSession = EntityHooksSession{};

    if (serverHandle)
    {
        auto createInterface = reinterpret_cast<CreateInterfaceFn>(DLSYM(serverHandle, CREATEINTERFACE_PROCNAME));
        if (createInterface)
        {
            void* iface = createInterface(goldsrcext::svencoop::kSvenCoopEntityHooksExtInterfaceName, nullptr);
            if (iface)
            {
                outSession->host    = static_cast<goldsrcext::svencoop::ISvenCoopEntityHooksExt*>(iface);
                outSession->backend = BackendKind::kHostNative;
                return true;
            }
        }
    }

#if INTPTR_MAX == INT32_MAX
    return AcquireLegacyEntityHooksHost(serverBase, outSession);
#else
    (void)serverBase;
    LOG_ERROR(PLID,
              "Host server DLL does not expose %s; legacy 32-bit gamedata hooks are unavailable on 64-bit.",
              goldsrcext::svencoop::kSvenCoopEntityHooksExtInterfaceName);
    return false;
#endif
}

bool ActivateEntityHooksHost(EntityHooksSession* session)
{
    if (!session || !session->host)
        return false;

#if INTPTR_MAX == INT32_MAX
    if (session->backend == BackendKind::kLegacy32Bit)
        return ActivateLegacyEntityHooksHost(session);
#endif

    return true;
}

void ReleaseEntityHooksHost(EntityHooksSession* session)
{
    if (!session)
        return;

#if INTPTR_MAX == INT32_MAX
    if (session->backend == BackendKind::kLegacy32Bit)
    {
        ReleaseLegacyEntityHooksHost(session);
        return;
    }
#endif

    *session = EntityHooksSession{};
}

} // namespace asexthook_bridge
