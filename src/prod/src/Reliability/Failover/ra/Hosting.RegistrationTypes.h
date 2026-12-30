#pragma once

#include "Common/ActivityDescription.h"
#include "Infrastructure.SchedulingTypes.h"
#include "Reliability/Failover/common/FailoverConfigTypes.h"
#include "Reliability/Failover/common/UpgradeTypes.h"
#include "Reliability/Failover/common/ServiceTypeNotificationReplyMessageBody.h"
#include "ServiceModel/hosting2/ServiceTypeRegistration.h"
#include "Hosting2/HostingPointerTypes.h"
#include "Infrastructure.IRetryPolicy.h"
#include "Infrastructure.RetryState.h"
#include "Infrastructure.LinearRetryPolicy.h"
#include "Infrastructure.EntityRetryComponent.h"
#include "Hosting.FindServiceTypeRegistrationErrorCode.h"
#include "Hosting.FindServiceTypeRegistrationErrorList.h"
#include "Hosting.TerminateServiceHostReason.h"
#include "Hosting.ServiceTypeMapEntity.h"

using IntConfigEntry = Common::ConfigEntry<int>;

#include "Hosting.ServiceTypeMap.h"
#include "Hosting.HostingEventHandler.h"
#include "Hosting.HostingAdapter.h"
#include "Hosting.ServiceTypeRegistrationChangeStateMachineAction.h"
#include "Hosting.TerminateHostStateMachineAction.h"
