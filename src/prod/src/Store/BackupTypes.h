#pragma once

#include <unordered_set>
#include "Common/DateTime.h"
#include "Common/Serializable.h"
#include "Common/Global.h"
#include "Common/ISizeEstimator.h"
import opensf.common.json;
#include "Common/ScopedHeap.h"
#include "ServiceModel/Constants.h"

namespace Naming { class PartitionInfo; }

#include "ServiceModel/ServicePartitionInformation.h"
#include "BackupRestoreData.h"
