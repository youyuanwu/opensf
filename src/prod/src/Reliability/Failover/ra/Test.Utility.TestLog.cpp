//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#include <boost/test/unit_test.hpp>
#include "Common/Global.h"
#include "Common/RwLock.h"

import opensf.common.tracing;
import opensf.failover.ra.testing;

using namespace Reliability::ReconfigurationAgentComponent::ReliabilityUnitTest;

Common::Global<Common::ExclusiveLock> TestLog::lock_ = Common::make_global<Common::ExclusiveLock>();