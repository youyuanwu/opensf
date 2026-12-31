// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include "Common/ApiMonitoring.ApiNameDescription.h"
#include "Common/Guid.h"
#include "Common/macro.h"
#include "Common/StopwatchTime.h"

namespace Common
{
    namespace ApiMonitoring
    {
        class MonitoringData
        {
        DEFAULT_COPY_ASSIGNMENT(MonitoringData)
        DEFAULT_COPY_CONSTRUCTOR(MonitoringData)

        public:
            MonitoringData(
                Common::Guid const & partitionId,
                std::int64_t replicaId,
                std::int64_t replicaInstanceId,
                ApiNameDescription apiName,
                Common::StopwatchTime startTime) :
                partitionId_(partitionId),
                replicaId_(replicaId),
                replicaInstanceId_(replicaInstanceId),
                apiName_(std::move(apiName)),
                startTime_(startTime)
            {
            }

            MonitoringData(MonitoringData && other) :
                partitionId_(std::move(other.partitionId_)),
                replicaId_(std::move(other.replicaId_)),
                replicaInstanceId_(std::move(other.replicaInstanceId_)),
                apiName_(std::move(other.apiName_)),
                startTime_(std::move(other.startTime_)),
                serviceType_(std::move(other.serviceType_))
            {
            }

            MonitoringData & operator=(MonitoringData && other)                
            {
                if (this != &other)
                {
                    partitionId_ = std::move(other.partitionId_);
                    replicaId_ = std::move(other.replicaId_);
                    replicaInstanceId_ = std::move(other.replicaInstanceId_);
                    apiName_ = std::move(other.apiName_);
                    startTime_ = std::move(other.startTime_);
					serviceType_ = std::move(other.serviceType_);
                }

                return *this;
            }

            __declspec(property(get = get_PartitionId)) Common::Guid const & PartitionId;
            Common::Guid const & get_PartitionId() const { return partitionId_; }

            __declspec(property(get = get_ReplicaId)) std::int64_t ReplicaId;
            std::int64_t get_ReplicaId() const { return replicaId_; }

            __declspec(property(get = get_ReplicaInstanceId)) std::int64_t ReplicaInstanceId;
            std::int64_t get_ReplicaInstanceId() const { return replicaInstanceId_; }

            __declspec(property(get = get_Api)) ApiNameDescription const & Api;
            ApiNameDescription const & get_Api() const { return apiName_; }

            __declspec(property(get = get_StartTime)) Common::StopwatchTime StartTime;
            Common::StopwatchTime get_StartTime() const { return startTime_; }

            __declspec(property(get = get_ServiceType, put=set_ServiceType)) std::wstring const & ServiceType;
            std::wstring const & get_ServiceType() const { return serviceType_; }

            void set_ServiceType(std::wstring const & value) { serviceType_ = value; }

        private:
            Common::Guid partitionId_;
            std::int64_t replicaId_;
            std::int64_t replicaInstanceId_;
            Common::StopwatchTime startTime_;
            ApiNameDescription apiName_;

            // Todo: avoid copying strings
            std::wstring serviceType_;
        };
    }
}


