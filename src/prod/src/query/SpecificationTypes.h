#pragma once

#include "HandlerTypes.h"
#include "Common/TraceEventWriter.h"
#include "Common/CompletedAsyncOperation.h"
#include "ServiceModel/QueryResultTypes.h"
namespace ServiceModel { class ServiceTypeIdentifier; }
#include "ServiceModel/SystemServiceApplicationNameHelper.h"
#include "client/ClientServerTransport/ClientServerRequestMessage.h"
#include "client/ClientServerTransport/QueryMessageTypes.h"
#include "QueryEventSource.h"
#include "QueryConfig.h"
#include "QueryMessage.h"
#include "QueryAddress.h"
#include "QuerySpecificationStore.h"
#include "ParallelQuerySpecification.h"
#include "SequentialQuerySpecification.h"
#include "AggregateHealthParallelQuerySpecificationBase.h"
#include "QueryMessageUtility.h"
