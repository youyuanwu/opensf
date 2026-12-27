#pragma once

#include "TransactionTypes.h"
#include "SettingsTypes.h"
#include "MonitoringTypes.h"

#include "CompletionTask.h"
#include "ILoggingReplicatorToVersionManager.h"

#include "RecoveryInformation.h"
#include "ILoggingReplicator.h"
#include "IStateProviderManager.h"
#include "IVersionProvider.h"
#include "IInternalVersionManager.h"
#include "IDataLossHandler.h"
#include "IBackupFolderInfo.h"

#include "Epoch.h"
#include "TRInternalSettings.h"
#include "SLInternalSettings.h"

#include "IBackupRestoreProvider.h"

#include "AbortReason.h"
#include "TransactionStateMachine.h"
#include "TREventSource.h"
#include "IOMonitor.h"
