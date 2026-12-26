#pragma once

#include <unordered_set>
#include "Common/DateTime.h"
#include "Common/EnumJsonSerializer.h"
#include "Common/Global.h"
#include "Common/ISizeEstimator.h"
#include "Common/JsonReaderHelper.h"
#include "Common/ScopedHeap.h"
#include "ServiceModel/Constants.h"

namespace Naming { class PartitionInfo; }

#include "ServiceModel/ServicePartitionInformation.h"
#include "BackupRestoreData.h"
