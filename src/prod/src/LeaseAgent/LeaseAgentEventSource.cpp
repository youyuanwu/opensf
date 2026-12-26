// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/Global.h"

module opensf.lease.events;

Common::Global<LeaseWrapper::LeaseAgentEventSource> LeaseWrapper::LeaseAgentEventSource::Events = Common::make_global<LeaseWrapper::LeaseAgentEventSource>();
