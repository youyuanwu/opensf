// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <string>
#include <vector>
#include "Common/AsyncOperationFwd.h"

namespace Common
{
    class ActivityId;
    class ComponentRoot;
    class ErrorCode;
    class TimeSpan;
}

namespace Naming { class PartitionInfo; }
namespace Query { class QueryGateway; }
namespace Reliability
{
    struct ConsistencyUnitId;
    class GenerationNumber;
    class ServiceResolver;
    class ServiceTableEntry;
}

namespace SystemServices
{
    class SystemServiceLocation;
    class SystemServiceResolver;
    typedef std::shared_ptr<SystemServiceResolver> SystemServiceResolverSPtr;

    class SystemServiceResolver
    {
    public:
        static SystemServiceResolverSPtr Create(
            Query::QueryGateway & query,
            Reliability::ServiceResolver & resolver,
            Common::ComponentRoot const &);

        Common::AsyncOperationSPtr BeginResolve(
            std::wstring const & serviceName,
            Common::ActivityId const &,
            Common::TimeSpan const,
            Common::AsyncCallback const &,
            Common::AsyncOperationSPtr const &);

        Common::AsyncOperationSPtr BeginResolve(
            Reliability::ConsistencyUnitId const &,
            Common::ActivityId const &,
            Common::TimeSpan const,
            Common::AsyncCallback const &,
            Common::AsyncOperationSPtr const &);

        Common::ErrorCode EndResolve(
            Common::AsyncOperationSPtr const &, 
            SystemServiceLocation & primaryLocation,
            std::vector<std::wstring> & secondaryLocations);

        Common::ErrorCode EndResolve(
            Common::AsyncOperationSPtr const &,
            std::vector<Reliability::ServiceTableEntry> & serviceEntries,
            Naming::PartitionInfo & partitionInfo,
            Reliability::GenerationNumber & generation);

        void MarkLocationStale(std::wstring const & serviceName);

        void MarkLocationStale(Reliability::ConsistencyUnitId const &);

    private:
        SystemServiceResolver(
            Query::QueryGateway & query,
            Reliability::ServiceResolver & resolver,
            Common::ComponentRoot const &);

        class Impl;
        std::unique_ptr<SystemServiceResolver::Impl> implUPtr_;
    };
}
