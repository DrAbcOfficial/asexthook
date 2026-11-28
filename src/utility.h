#pragma once

#include <cstddef>

#define GetEntVarsVTable(var) ((var) == nullptr ? nullptr : ENT(var)->pvPrivateData)

constexpr std::size_t OFFSET_ENTVAR = sizeof(void*);

inline edict_t* PrivateToEdict(void* PrivateData)
{
    if (PrivateData == nullptr)
        return nullptr;
    entvars_t* pev = *reinterpret_cast<entvars_t**>(static_cast<char*>(PrivateData) + OFFSET_ENTVAR);
    if (pev == nullptr)
        return nullptr;
    return pev->pContainingEntity;
}
