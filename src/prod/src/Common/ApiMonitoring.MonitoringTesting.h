// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <memory>
#include <utility>
#include "Common/ApiMonitoring.ApiCallDescription.h"
#include "Common/ApiMonitoring.ApiName.h"
#include "Common/ApiMonitoring.ApiNameDescription.h"
#include "Common/ApiMonitoring.InterfaceName.h"
#include "Common/ApiMonitoring.MonitoringData.h"
#include "Common/ApiMonitoring.MonitoringParameters.h"
#include "Common/ApiMonitoring.Pointers.h"
#include "Common/Guid.h"
#include "Common/Stopwatch.h"
#include "Common/StopwatchTime.h"
#include "Common/TimeSpan.h"

namespace Common
{
    namespace ApiMonitoring
    {
		namespace MonitoringTesting
		{
			namespace EnabledTraceFlags
			{
				enum Enum
				{
					None = 0,
					Slow = 1,
					LifeCycle = 2,
					All = 3
				};
			}

			class CallDescriptionTesting
			{
			public:
				static ApiCallDescriptionSPtr Create(
					std::int64_t replicaId)
				{
					return Create(replicaId, TimeSpan::MaxValue, Stopwatch::Now());
				}

				static ApiCallDescriptionSPtr Create(
					std::int64_t replicaId,
					StopwatchTime startTime)
				{
					return Create(replicaId, TimeSpan::MaxValue, startTime);
				}

				static ApiCallDescriptionSPtr Create(
					std::int64_t replicaId,
					TimeSpan slowDuration,
					StopwatchTime startTime)
				{
					return Create(replicaId, true, EnabledTraceFlags::All, slowDuration, startTime);
				}

				static ApiCallDescriptionSPtr Create(
					std::int64_t replicaId,
					bool enableHealth,
					EnabledTraceFlags::Enum traceFlags,
					TimeSpan slowDuration)
				{
					return Create(replicaId, enableHealth, traceFlags, slowDuration, Stopwatch::Now());
				}

				static ApiCallDescriptionSPtr Create(
					std::int64_t replicaId,
					bool enableHealth,
					EnabledTraceFlags::Enum traceFlags,
					TimeSpan slowDuration,
					StopwatchTime startTime)
				{
					return Create(replicaId, enableHealth, traceFlags, slowDuration, startTime, TimeSpan::MaxValue);
				}

				static ApiCallDescriptionSPtr Create(
					std::int64_t replicaId,
					bool enableHealth,
					EnabledTraceFlags::Enum traceFlags,
					TimeSpan slowDuration,
					StopwatchTime startTime,
					TimeSpan periodicTraceDuration)
				{
					bool slowTraceEnabled = traceFlags == EnabledTraceFlags::Slow || traceFlags == EnabledTraceFlags::All;
					bool lifeCycleTraceEnabled = traceFlags == EnabledTraceFlags::LifeCycle || traceFlags == EnabledTraceFlags::All;

					ApiNameDescription nameDesc(InterfaceName::LastValidEnum, ApiName::LastValidEnum, L"");
					auto data = MonitoringData(Guid(), replicaId, 0, std::move(nameDesc), startTime);
					MonitoringParameters parameters(enableHealth, slowTraceEnabled, lifeCycleTraceEnabled, slowDuration, periodicTraceDuration);
					return std::make_shared<ApiCallDescription>(std::move(data), parameters);
				}
			};
        }
    }
}


