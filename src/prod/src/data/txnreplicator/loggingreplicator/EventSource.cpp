// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "LogObjectTrace.h"
#include "TracingHeaders.h"

import std;
import opensf.common.tracing;

using namespace Data;
using namespace Common;
using namespace Data::LoggingReplicator;

Common::Global<EventSource> EventSource::Events = Common::make_global<EventSource>();

void LogObjectTrace::Ctor(Common::Guid const & partition, std::int64_t replica, wchar_t const * name, void const * object)
{
    EventSource::Events->Ctor(partition, replica, name, reinterpret_cast<std::uintptr_t>(object));
}

void LogObjectTrace::Dtor(Common::Guid const & partition, std::int64_t replica, wchar_t const * name, void const * object)
{
    EventSource::Events->Dtor(partition, replica, name, reinterpret_cast<std::uintptr_t>(object));
}
