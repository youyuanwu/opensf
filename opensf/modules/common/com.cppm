module;

#include "Common/ComUnknownBaseDeclaration.h"
#include "Common/ComAsyncOperationContext.h"
#include "Common/ComCompletedAsyncOperationContext.h"
#include "Common/ComComponentRoot.h"
#include "Common/ComProxyAsyncOperation.h"
#include "Common/ComStringResult.h"

export module opensf.common.com;

export using ::BOOLEAN;
export using ::BYTE;
export using ::DWORD;
export using ::GUID;
export using ::HRESULT;
export using ::IID;
export using ::IID_IUnknown;
export using ::IUnknown;
export using ::LONG;
export using ::LONGLONG;
export using ::LPCWSTR;
export using ::ULONG;
export using ::ULONGLONG;
export using ::byte;
export using ::operator==;
export using ::operator!=;

export namespace opensf::abi
{
    inline constexpr auto NoInterface = E_NOINTERFACE;
}

export namespace Common
{
    using ::Common::ComAsyncOperationContext;
    using ::Common::ComAsyncOperationContextCPtr;
    using ::Common::ComCompletedAsyncOperationContext;
    using ::Common::ComComponentRoot;
    using ::Common::ComPointer;
    using ::Common::ComProxyAsyncOperation;
    using ::Common::ComStringCollectionResult;
    using ::Common::ComStringResult;
    using ::Common::ComUnknownBase;
    using ::Common::ComUtility;
}

// Qualified friend declarations need the factory templates, not a using-declaration.
export extern "C++" {
#include "Common/ComUnknownBase.h"
}
