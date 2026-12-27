#pragma once

#include "AllocationTags.h"
#include "data/txnreplicator/FactoryTypes.h"
#include "data/utilities/LockTypes.h"
#include "data/tstore/Store.Public.h"
#include "data/reliableconcurrentqueue/QueueInterfaces.h"

#ifdef FEATURE_DICTIONARY_NOTIFICATION_BATCHING
#include "../../utilities/KAutoHashTable.h"
#include "../../tstore/Diagnostics.h"
#include "../../utilities/Dictionary.h"
#include "../../utilities/DictionaryEnumerator.h"
#include "../../tstore/ConcurrentDictionary2.h"
#endif
#include "../../utilities/StatusConverter.h"
#include <SfStatus.h>
#include "../../common/DataCommon.h"

namespace Data
{
    namespace Interop
    {
        using ::_delete;
    }
}

#ifndef WIN32
#define UNDER_PAL
#endif
#define _EXPORTING
#include "../ReliableCollectionRuntime/dll/ReliableCollectionRuntime.h"
#include "../ReliableCollectionRuntime/dll/ReliableCollectionRuntime.Internal.h"
