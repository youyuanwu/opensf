module;

#include <sal.h>
#include <FabricAbi.h>

export module opensf.data.runtime;

export using ::BOOL;
export using ::GUID;
export using ::HRESULT;
export using ::LPCWSTR;
export using ::WCHAR;

// Select the host ABI, not the standalone SDK's alternate GUID and string types.
#define UNDER_PAL
#define _EXPORTING
export extern "C++" {
#include "data/interop/ReliableCollectionRuntime/dll/ReliableCollectionRuntime.h"
#include "data/interop/ReliableCollectionRuntime/dll/ReliableCollectionRuntime.Internal.h"
}

export namespace opensf::data
{
    inline constexpr auto StateProviderInfoV1Size = StateProvider_Info_V1_Size;
    inline constexpr auto ReliableCollectionApiVersion = RELIABLECOLLECTION_API_VERSION;
}
