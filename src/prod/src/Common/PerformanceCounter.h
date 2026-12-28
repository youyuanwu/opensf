// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <string>
#include <utility>
#include <stddef.h>
#ifndef OPENSF_IMPORT_COMPONENTS
#include <windef.h>
#endif

namespace Common
{
#ifndef OPENSF_IMPORT_COMPONENTS
	typedef LONGLONG PerformanceCounterValue;
	typedef unsigned __int32 PerformanceCounterId;
#endif

#define BEGIN_COUNTER_SET_DEFINITION(id, name, description, instanceType) \
public: \
	static Common::PerformanceCounterSet & GetCounterSet(); \
	inline static Common::PerformanceCounterSetDefinition const & Initialize() \
	{ \
		Common::Guid counterSetId(id); \
		Common::PerformanceCounterSetDefinition counterSet(counterSetId, name, description, instanceType); \

#define COUNTER_DEFINITION(counterId, counterType, name, description, ...) \
	{ \
		Common::PerformanceCounterDefinition counter(counterId, counterType, name, description); \
		counterSet.AddCounterDefinition(std::move(counter)); \
	} \

#define COUNTER_DEFINITION_WITH_BASE(counterId, baseCounterId, counterType, name, description, ...) \
	{ \
		Common::PerformanceCounterDefinition counter(counterId, baseCounterId, counterType, name, description); \
		counterSet.AddCounterDefinition(std::move(counter)); \
	} \

#define END_COUNTER_SET_DEFINITION() \
		Common::PerformanceProviderDefinition::Singleton()->AddCounterSetDefinition(std::move(counterSet)); \
		return Common::PerformanceProviderDefinition::Singleton()->GetCounterSetDefinition(counterSetId); \
	} \

#define DECLARE_COUNTER_INSTANCE(member) Common::PerformanceCounterData & member;

#define DECLARE_AVERAGE_TIME_COUNTER_INSTANCE(member) Common::PerformanceCounterAverageTimerData member; 

#define BEGIN_COUNTER_SET_INSTANCE(className) \
private: \
	Common::PerformanceCounterSetInstanceSPtr instance_; \
public: \
	static inline std::shared_ptr<className> CreateInstance(std::wstring const & instanceName) \
	{ \
		Common::PerformanceCounterSetInstanceSPtr instance = className::GetCounterSet().CreateCounterSetInstance(instanceName); \
		return std::make_shared<className>(std::move(instance)); \
	} \
	className(Common::PerformanceCounterSetInstanceSPtr && instance) : \
		
#define DEFINE_COUNTER_INSTANCE(member, counterId) member(instance->GetCounter(counterId)),
#define END_COUNTER_SET_INSTANCE() \
	instance_(std::move(instance)) \
	{ \
	} \
	
#define INITIALIZE_COUNTER_SET(className) \
	Common::PerformanceCounterSet & className::GetCounterSet() \
	{ \
		static auto counterSet = [] \
		{ \
			Common::PerformanceCounterSetDefinition const & definition = className::Initialize(); \
			auto result = std::make_shared<Common::PerformanceCounterSet>( \
				Common::PerformanceProviderDefinition::Singleton()->Identifier, \
				definition.Identifier, \
				definition.InstanceType); \
			for (auto const & entry : definition.CounterDefinitions) \
			{ \
				result->AddCounter(entry.second.Identifier, entry.second.Type); \
			} \
			return result; \
		}(); \
		return *counterSet; \
	}

}
