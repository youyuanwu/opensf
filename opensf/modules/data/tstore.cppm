module;

#include <windows.h>
#include "data/tstore/Constants.h"
#include "data/tstore/Index.h"
#include "data/tstore/RecordKind.h"

export module opensf.data.tstore;

export namespace Data::TStore
{
    using ::Data::TStore::Constants;
    using ::Data::TStore::Index;
    using ::Data::TStore::RecordKind;
}
