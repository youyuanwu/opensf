// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/PerformanceCounterApi.h"
import opensf.win32.scalars;
#include "Common/HResultImports.h"

#include <climits>
#include <iterator>
#include <memory>
#include <utility>
#include "Common/Guid.h"
#include "Common/ManagedPerformanceCounterSetWrapper.h"
#include "Common/PerformanceCounter.h"
#include "Common/PerformanceCounterDefinition.h"
#include "Common/PerformanceCounterSet.h"
#include "Common/PerformanceCounterSetDefinition.h"
#include "Common/PerformanceCounterSetInstance.h"
#include "Common/PerformanceCounterSetInstanceType.h"
#include "Common/PerformanceCounterType.h"
#include "Common/PerformanceProviderDefinition.h"

using namespace ManagedPerformanceCounter;
using namespace Common;

extern "C" {

//Should be called before creating instances.
HRESULT FabricPerfCounterCreateCounterSet(
    /* [in] */ PFABRIC_COUNTER_SET_INITIALIZER counterSetInitializer,
    /* [out][nullable_result] */ HANDLE* handle)
{
    Common::Guid counterSetId(counterSetInitializer->CounterSetId);
    Common::PerformanceCounterSetDefinition counterSetDefinition(
                counterSetId,
                counterSetInitializer->CounterSetName,
                counterSetInitializer->CounterSetDescription,
                (Common::PerformanceCounterSetInstanceType::Enum) counterSetInitializer->CounterSetInstanceType);
    
    PFABRIC_COUNTER_INITIALIZER counterInitializer = counterSetInitializer->Counters;
    for (ULONG i = 0; i < counterSetInitializer->NumCountersInSet; i++, counterInitializer++)
    {        
        if (counterInitializer->BaseCounterId == UINT_MAX)
        {
            Common::PerformanceCounterDefinition counterDefinition(
                    counterInitializer->CounterId,
                    (Common::PerformanceCounterType::Enum) counterInitializer->CounterType,
                    counterInitializer->CounterName,
                    counterInitializer->CounterDescription);
            counterSetDefinition.AddCounterDefinition(std::move(counterDefinition));
        }
        else
        {
            Common::PerformanceCounterDefinition counterDefinition(
                    counterInitializer->CounterId,
                    counterInitializer->BaseCounterId,
                    (Common::PerformanceCounterType::Enum) counterInitializer->CounterType,
                    counterInitializer->CounterName,
                    counterInitializer->CounterDescription);
            counterSetDefinition.AddCounterDefinition(std::move(counterDefinition));
        }
    }
    
    Common::PerformanceProviderDefinition::Singleton()->AddCounterSetDefinition(std::move(counterSetDefinition));
    Common::PerformanceCounterSetDefinition const & definition = Common::PerformanceProviderDefinition::Singleton()->GetCounterSetDefinition(counterSetId);
    
    std::shared_ptr<Common::PerformanceCounterSet> counterSet = std::make_shared<Common::PerformanceCounterSet>(
                Common::PerformanceProviderDefinition::Singleton()->Identifier,
                definition.Identifier,
                definition.InstanceType);
    auto counters = definition.CounterDefinitions;
    for (auto it = begin(counters); end(counters) != it; ++it)
    {
        counterSet->AddCounter(it->second.Identifier, it->second.Type);
    }
    *handle = new ManagedPerformanceCounterSetWrapper(counterSet);
    return S_OK;
}

HRESULT FabricPerfCounterCreateCounterSetInstance(
    /* [in] */ HANDLE hCounterSet,
    /* [in] */ PCWSTR instanceName,
    /* [out][nullable_result] */ HANDLE* handle)
{
    HRESULT hresult = Common::HResultValues::NotImplemented;
    PerformanceCounterSetInstance *instance = nullptr;
    ManagedPerformanceCounterSetWrapper *counterSetPtr = (ManagedPerformanceCounterSetWrapper *)hCounterSet;
    std::shared_ptr<Common::PerformanceCounterSet> counterSet = counterSetPtr->PerfCounterSet;
    //Create CounterSet without allocating backing storage for performance counters.
    hresult = counterSet->CreateCounterSetInstance(instanceName, false, true, instance);
    *handle = instance;
    return hresult;
}

HRESULT FabricPerfCounterSetPerformanceCounterRefValue(
    /* [in] */ HANDLE hCounterSetInstance,
    /* [in] */ PerformanceCounterId id,
    /* [in] */ void *counterAddress)
{
    Common::PerformanceCounterSetInstance *PerformanceCounterSetInstance = (Common::PerformanceCounterSetInstance *)hCounterSetInstance;
    return PerformanceCounterSetInstance->SetCounterRefValue(id, counterAddress);
}

HRESULT FabricPerfCounterDeleteCounterSetInstance(/* [in] */ HANDLE hCounterSetInstance)
{
    Common::PerformanceCounterSetInstance *genericCounterSetInstance = (Common::PerformanceCounterSetInstance*)hCounterSetInstance;
    delete genericCounterSetInstance;
    return S_OK;
}

HRESULT FabricPerfCounterDeleteCounterSet(/* [in] */ HANDLE hCounterSet)
{
    ManagedPerformanceCounterSetWrapper *counterSetPtr = (ManagedPerformanceCounterSetWrapper *)hCounterSet;
    delete counterSetPtr;
    return S_OK;
}

}
