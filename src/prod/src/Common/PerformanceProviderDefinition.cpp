// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/PerformanceProviderDefinition.h"

#include <utility>
#include "Common/AssertWF.h"
#include "Common/Global.h"
#include "Common/Guid.h"
#include "Common/PerformanceCounterSetDefinition.h"
#include "Common/RwLock.h"

using namespace Common;

Guid PerformanceProviderDefinition::identifier_(L"B8225977-FE30-42B6-A071-E8F591988F9C");

Global<PerformanceProviderDefinition> PerformanceProviderDefinition::singletonInstance_ = make_global<PerformanceProviderDefinition>();

PerformanceProviderDefinition::PerformanceProviderDefinition(void)
{
}

PerformanceProviderDefinition::~PerformanceProviderDefinition(void)
{
}

void PerformanceProviderDefinition::AddCounterSetDefinition(PerformanceCounterSetDefinition & performanceCounterSetDefinition)
{
    AcquireExclusiveLock lock(counterSetDefinitionsLock_);

    auto it = counterSetDefinitions_.find(performanceCounterSetDefinition.Identifier);

    ASSERT_IF(counterSetDefinitions_.end() != it, "Counter set already exists");

    counterSetDefinitions_.insert(std::make_pair(performanceCounterSetDefinition.Identifier, performanceCounterSetDefinition));
}

void PerformanceProviderDefinition::AddCounterSetDefinition(PerformanceCounterSetDefinition && performanceCounterSetDefinition)
{
    AcquireExclusiveLock lock(counterSetDefinitionsLock_);

    auto it = counterSetDefinitions_.find(performanceCounterSetDefinition.Identifier);

    ASSERT_IF(counterSetDefinitions_.end() != it, "Counter set already exists");

    counterSetDefinitions_.insert(std::make_pair(performanceCounterSetDefinition.Identifier, std::move(performanceCounterSetDefinition)));
}
        
PerformanceCounterSetDefinition const & PerformanceProviderDefinition::GetCounterSetDefinition(Guid const & counterSetId)
{
    AcquireReadLock lock(counterSetDefinitionsLock_);

    auto it = counterSetDefinitions_.find(counterSetId);

    ASSERT_IF(counterSetDefinitions_.end() == it, "Counter set not defined");

    return it->second;
}
