#pragma once

#ifdef OPENSF_IMPORT_COMPONENTS
import opensf.servicemodel.query;
#else
#include "ServiceModel/QueryArgumentMap.h"
#endif
#include "ServiceModel/Query/QueryNames.h"
#include "ServiceModel/Query/QueryType.h"
#include "ServiceModel/Query/QueryRequestMessageBody.h"
#include "QueryAddressHeader.h"
#include "QueryTcpMessage.h"
