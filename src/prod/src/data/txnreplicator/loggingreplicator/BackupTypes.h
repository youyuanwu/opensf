#pragma once

#ifdef OPENSF_IMPORT_FABRIC_TYPES
import opensf.fabrictypes.internal;
#else
#include "ServiceModel/InternalFabricTypes.h"
#endif
#include "RecoveryTypes.h"
#include "BackupRecordTypes.h"
#include "../common/BackupVersion.h"
#include "../common/BackupInfo.h"
#include "../common/IBackupCallbackHandler.h"
#include "../common/IBackupFolderInfo.h"
#include "../common/IBackupRestoreProvider.h"
#include "IBackupManager.h"

#include "BackupMetadataFileProperties.h"
#include "BackupMetadataFile.h"
#include "BackupFolderInfo.h"
namespace LoggingReplicatorTests { class BackupManagerTests; }
#include "BackupManager.h"
