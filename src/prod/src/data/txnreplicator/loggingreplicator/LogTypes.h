#pragma once

#include "AllocationTags.h"
#include "data/logicallog/LogTypes.h"
#include "../common/ReplicationTypes.h"
#include "../logrecordlib/ReaderTypes.h"
#include "../logrecordlib/CopyTypes.h"
#include "VersionManager.Public.h"
#include "LoggingReplicator.Internal.h"
#include "TracingHeaders.h"
#include "TraceMacros.h"

#include "NotificationKey.h"
#include "NotificationKeyComparer.h"
#include "VersionManager.h"

// LoggingReplicator
#include "Pointers.h"
#include "RecoveredOrCopiedCheckpointState.h"
#include "IOperation.h"
#include "IOperationStream.h"
#include "RoleContextDrainState.h"

// This is a Win32 based Filelog
#ifndef PLATFORM_UNIX
#include "FileLog.h"
#endif

#include "FaultyFileLog.h"
#include "MemoryLog.h"
#include "MemoryLogReadStream.h"
#include "TransactionMap.h"
#include "LogRecordsMap.h"
#include "LoggedRecords.h"
#include "ILogManager.h"
#include "IFlushCallbackProcessor.h"
#include "ICompletedRecordsProcessor.h"
#include "PhysicalLogWriterCallbackManager.h"
#include "PhysicalLogWriter.h"
#include "LogManager.h"
#include "FileLogManager.h"
#include "KLogManager.h"
#include "MemoryLogManager.h"
