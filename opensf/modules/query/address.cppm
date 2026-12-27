module;

#include <vector>
#include "Common/ErrorCode.h"
#include "Common/Global.h"
#include "Common/TextTraceComponent.h"

namespace Common { class ActivityId; }
namespace ServiceModel { class QueryArgumentMap; }

#include "query/QueryAddress.h"
#include "query/QueryAddressGenerator.h"
#include "query/QueryAddresses.h"

export module opensf.query.address;

export namespace Query
{
    using ::Query::QueryAddress;
    using ::Query::QueryAddressGenerator;
    using ::Query::QueryAddresses;
}
