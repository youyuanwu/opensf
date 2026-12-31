// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceGroup.ServiceBase.h"
#include "Common/ParameterValidator.h"
#include "ServiceGroup.Constants.h"
#include "ServiceGroup.ServiceGroupCommonEventSource.h"

import std;
import opensf.common.tracing;

using namespace ServiceGroup;

//
// Constructor/Destructor.
//
CBaseServiceGroup::CBaseServiceGroup(void)
{
}

CBaseServiceGroup::~CBaseServiceGroup(void)
{
}

//
// Refreshes load metric information based on new data.
//
HRESULT CBaseServiceGroup::UpdateLoadMetrics(
    /* [in] */ FABRIC_PARTITION_ID partitionId,
    /* [in] */ std::uint32_t metricCount,
    /* [in] */ const FABRIC_LOAD_METRIC* metrics,
    /* [out] */ FABRIC_LOAD_METRIC** computedMetrics)
{

    ServiceGroupCommonEventSource::GetEvents().Info_0_ServiceGroupCommon(
        partitionIdString_,
        reinterpret_cast<std::uintptr_t>(this)
        );

    Common::AcquireWriteLock lockPartition(lock_);

    HRESULT hr = S_OK;
    Common::Guid serviceReporting(partitionId);
    auto lookupServiceReporting = loadReporting_.find(serviceReporting);
    if (loadReporting_.end() == lookupServiceReporting)
    {
        LoadMetrics newMetrics;
        for (std::uint32_t indexMetric = 0; indexMetric < metricCount; indexMetric++)
        {
            auto error = Common::ParameterValidator::IsValid(metrics[indexMetric].Name, Common::ParameterValidator::MinStringSize, Common::ParameterValidator::MaxNameSize);
            if (!error.IsSuccess())
            {
                ServiceGroupCommonEventSource::GetEvents().Error_0_ServiceGroupCommon(
                    partitionIdString_,
                    reinterpret_cast<std::uintptr_t>(this)
                    );
    
                return error.ToHResult();
            }
            try
            {
                std::wstring metricName(metrics[indexMetric].Name);
                if (newMetrics.end() != newMetrics.find(metricName))
                {
                    ServiceGroupCommonEventSource::GetEvents().Warning_0_ServiceGroupCommon(
                        partitionIdString_,
                        reinterpret_cast<std::uintptr_t>(this),
                        metrics[indexMetric].Name
                        );

                    newMetrics[metricName] = metrics[indexMetric].Value;
                }
                else
                {
                    newMetrics.emplace(metricName, metrics[indexMetric].Value);
                }

                ServiceGroupCommonEventSource::GetEvents().Info_1_ServiceGroupCommon(
                    partitionIdString_,
                    reinterpret_cast<std::uintptr_t>(this),
                    metricName.c_str(),
                    metrics[indexMetric].Value,
                    serviceReporting
                    );
            }
            catch (std::bad_alloc const &) { hr = E_OUTOFMEMORY; }
            catch (...) { hr = E_FAIL; }
            if (FAILED(hr))
            {
                ServiceGroupCommonEventSource::GetEvents().Error_1_ServiceGroupCommon(
                    partitionIdString_,
                    reinterpret_cast<std::uintptr_t>(this)
                    );

                return hr;
            }
        }
        try
        {
            loadReporting_.emplace(serviceReporting, std::move(newMetrics));
        }
        catch (std::bad_alloc const &) { hr = E_OUTOFMEMORY; }
        catch (...) { hr = E_FAIL; }
        if (FAILED(hr))
        {
            ServiceGroupCommonEventSource::GetEvents().Error_1_ServiceGroupCommon(
                partitionIdString_,
                reinterpret_cast<std::uintptr_t>(this)
                );
            
            return hr;
        }
    }
    else
    {
        for (std::uint32_t indexMetric = 0; indexMetric < metricCount; indexMetric++)
        {
            auto error = Common::ParameterValidator::IsValid(metrics[indexMetric].Name, Common::ParameterValidator::MinStringSize, Common::ParameterValidator::MaxNameSize);
            if (!error.IsSuccess())
            {
                ServiceGroupCommonEventSource::GetEvents().Error_0_ServiceGroupCommon(
                    partitionIdString_,
                    reinterpret_cast<std::uintptr_t>(this)
                    );
    
                return error.ToHResult();
            }
            try
            {
                std::wstring metricName(metrics[indexMetric].Name);
                if (lookupServiceReporting->second.end() != lookupServiceReporting->second.find(metricName))
                {
                    if (lookupServiceReporting->second[metricName] == metrics[indexMetric].Value)
                    {
                        ServiceGroupCommonEventSource::GetEvents().Info_2_ServiceGroupCommon(
                            partitionIdString_,
                            reinterpret_cast<std::uintptr_t>(this),
                            metricName.c_str(),
                            metrics[indexMetric].Value,
                            serviceReporting
                            );
                    }

                    lookupServiceReporting->second[metricName] = metrics[indexMetric].Value;
                }
                else
                {
                    lookupServiceReporting->second.emplace(metricName, metrics[indexMetric].Value);
                }

                ServiceGroupCommonEventSource::GetEvents().Info_1_ServiceGroupCommon(
                    partitionIdString_,
                    reinterpret_cast<std::uintptr_t>(this),
                    metricName.c_str(),
                    metrics[indexMetric].Value,
                    serviceReporting
                    );
            }
            catch (std::bad_alloc const &) { hr = E_OUTOFMEMORY; }
            catch (...) { hr = E_FAIL; }
            if (FAILED(hr))
            {
                ServiceGroupCommonEventSource::GetEvents().Error_2_ServiceGroupCommon(
                    partitionIdString_,
                    reinterpret_cast<std::uintptr_t>(this)
                    );

                return hr;
            }
        }
    }
    std::unique_ptr<FABRIC_LOAD_METRIC[]> updatedMetrics(new (std::nothrow) FABRIC_LOAD_METRIC[metricCount]);
    if (NULL == updatedMetrics)
    {
       return E_OUTOFMEMORY;
    }
    for (std::uint32_t indexMetric = 0; indexMetric < metricCount; indexMetric++)
    {
        updatedMetrics[indexMetric].Name = metrics[indexMetric].Name;
        updatedMetrics[indexMetric].Value = 0;
        updatedMetrics[indexMetric].Reserved = NULL;
        
        for (auto const & service : loadReporting_)
        {
            try
            {
                std::wstring metricName(updatedMetrics[indexMetric].Name);
                auto const metric = service.second.find(metricName);
                if (metric != service.second.end())
                {
                    if (metric->second > UINT32_MAX - updatedMetrics[indexMetric].Value)
                    {
                        ServiceGroupCommonEventSource::GetEvents().Error_3_ServiceGroupCommon(
                            partitionIdString_,
                            reinterpret_cast<std::uintptr_t>(this)
                            );
                        return E_INVALIDARG;
                    }
                    updatedMetrics[indexMetric].Value += metric->second;
                }
            }
            catch (std::bad_alloc const &) { hr = E_OUTOFMEMORY; }
            catch (...) { hr = E_FAIL; }
            if (FAILED(hr))
            {
                ServiceGroupCommonEventSource::GetEvents().Error_4_ServiceGroupCommon(
                    partitionIdString_,
                    reinterpret_cast<std::uintptr_t>(this)
                    );
        
                return hr;
            }
        }

        ServiceGroupCommonEventSource::GetEvents().Info_3_ServiceGroupCommon(
            partitionIdString_,
            reinterpret_cast<std::uintptr_t>(this),
            updatedMetrics[indexMetric].Name,
            updatedMetrics[indexMetric].Value
            );
    }
    *computedMetrics = updatedMetrics.release();
    return hr;
}
