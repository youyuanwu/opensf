#pragma once

#include <ComMethods.h>

extern "C" const IID IID_IUnknown;

struct __declspec(uuid("00000000-0000-0000-C000-000000000046")) IUnknown
{
    virtual HRESULT __cdecl QueryInterface(IID const & riid, void **result) = 0;
    virtual ULONG __cdecl AddRef() = 0;
    virtual ULONG __cdecl Release() = 0;

    template <class Q> HRESULT __cdecl QueryInterface(Q **result)
    {
        return QueryInterface(__uuidof(Q), reinterpret_cast<void **>(result));
    }
};
