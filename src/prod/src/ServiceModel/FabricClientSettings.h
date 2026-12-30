// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/IntegerTypes.h"

namespace ServiceModel
{
    class FabricClientSettings
        : Common::TextTraceComponent<Common::TraceTaskCodes::ServiceModel>
    {
        DENY_COPY(FabricClientSettings);
        DEFAULT_MOVE_CONSTRUCTOR(FabricClientSettings);
        DEFAULT_MOVE_ASSIGNMENT(FabricClientSettings);
    public:
        static const size_t MaxClientFriendlyNameLength;
        static const uint32 DefaultPartitionLocationCacheBucketCount;
        static const uint32 DefaultNotificationGatewayConnectionTimeoutInSeconds;
        static const uint32 DefaultNotificationCacheUpdateTimeoutInSeconds;
        static const uint32 DefaultAuthTokenBufferSize;

    public:
        FabricClientSettings();

        FabricClientSettings(
            uint32 partitionLocationCacheLimit,
            uint32 keepAliveIntervalInSeconds,
            uint32 serviceChangePollIntervalInSeconds,
            uint32 connectionInitializationTimeoutInSeconds,
            uint32 healthOperationTimeoutInSeconds,
            uint32 healthReportSendIntervalInSeconds,
            uint32 connectionIdleTimeoutInSeconds);

        FabricClientSettings(
            std::wstring const & clientFriendlyName,
            uint32 partitionLocationCacheLimit,
            uint32 keepAliveIntervalInSeconds,
            uint32 serviceChangePollIntervalInSeconds,
            uint32 connectionInitializationTimeoutInSeconds,
            uint32 healthOperationTimeoutInSeconds,
            uint32 healthReportSendIntervalInSeconds,
            uint32 healthReportRetrySendIntervalInSeconds,
            uint32 partitionLocationCacheBucketCount,
            uint32 notificationGatewayConnectionTimeoutInSeconds,
            uint32 notificationCacheUpdateTimeoutInSeconds,
            uint32 authTokenBufferSize,
            uint32 connectionIdleTimeoutInSeconds);

        ~FabricClientSettings();

        __declspec(property(get=get_ClientFriendlyName)) std::wstring const & ClientFriendlyName;
        std::wstring const & get_ClientFriendlyName() const { return clientFriendlyName_; }
        void SetClientFriendlyName(std::wstring const & value) { clientFriendlyName_ = value; }

        __declspec(property(get=get_PartitionLocationCacheLimit)) uint32 PartitionLocationCacheLimit;
        uint32 get_PartitionLocationCacheLimit() const { return partitionLocationCacheLimit_; }
        void SetPartitionLocationCacheLimit(uint32 value) { partitionLocationCacheLimit_ = value; }

        __declspec(property(get=get_KeepAliveIntervalInSeconds)) uint32 KeepAliveIntervalInSeconds;
        uint32 get_KeepAliveIntervalInSeconds() const { return keepAliveIntervalInSeconds_; }

        __declspec(property(get=get_ServiceChangePollIntervalInSeconds)) uint32 ServiceChangePollIntervalInSeconds;
        uint32 get_ServiceChangePollIntervalInSeconds() const { return serviceChangePollIntervalInSeconds_; }
        void SetServiceChangePollIntervalInSeconds(uint32 value) { serviceChangePollIntervalInSeconds_ = value; }

        __declspec(property(get=get_ConnectionInitializationTimeoutInSeconds)) uint32 ConnectionInitializationTimeoutInSeconds;
        uint32 get_ConnectionInitializationTimeoutInSeconds() const { return connectionInitializationTimeoutInSeconds_; }

        __declspec(property(get=get_HealthOperationTimeoutInSeconds)) uint32 HealthOperationTimeoutInSeconds;
        uint32 get_HealthOperationTimeoutInSeconds() const { return healthOperationTimeoutInSeconds_; }

        __declspec(property(get=get_HealthReportSendIntervalInSeconds)) uint32 HealthReportSendIntervalInSeconds;
        uint32 get_HealthReportSendIntervalInSeconds() const { return healthReportSendIntervalInSeconds_; }
        void SetHealthReportSendIntervalInSeconds(uint32 value) { healthReportSendIntervalInSeconds_ = value; }

        __declspec(property(get=get_HealthReportRetrySendIntervalInSeconds)) uint32 HealthReportRetrySendIntervalInSeconds;
        uint32 get_HealthReportRetrySendIntervalInSeconds() const { return healthReportRetrySendIntervalInSeconds_; }

        __declspec(property(get=get_PartitionLocationCacheBucketCount)) uint32 PartitionLocationCacheBucketCount;
        uint32 get_PartitionLocationCacheBucketCount() const { return partitionLocationCacheBucketCount_; }
        void SetPartitionLocationCacheBucketCount(uint32 value) { partitionLocationCacheBucketCount_ = value; }

        __declspec(property(get=get_NotificationGatewayConnectionTimeoutInSeconds)) uint32 NotificationGatewayConnectionTimeoutInSeconds;
        uint32 get_NotificationGatewayConnectionTimeoutInSeconds() const { return notificationGatewayConnectionTimeoutInSeconds_; }
        void SetNotificationGatewayConnectionTimeoutInSeconds(uint32 value) { notificationGatewayConnectionTimeoutInSeconds_ = value; }

        __declspec(property(get=get_NotificationCacheUpdateTimeoutInSeconds)) uint32 NotificationCacheUpdateTimeoutInSeconds;
        uint32 get_NotificationCacheUpdateTimeoutInSeconds() const { return notificationCacheUpdateTimeoutInSeconds_; }
        void SetNotificationCacheUpdateTimeoutInSeconds(uint32 value) { notificationCacheUpdateTimeoutInSeconds_ = value; }

        __declspec(property(get=get_AuthTokenBufferSize)) uint32 AuthTokenBufferSize;
        uint32 get_AuthTokenBufferSize() const { return authTokenBufferSize_; }
        void SetAuthTokenBufferSize(uint32 value) { authTokenBufferSize_ = value; }

        __declspec(property(get=get_ConnectionIdleTimeoutInSeconds)) uint32 ConnectionIdleTimeoutInSeconds;
        uint32 get_ConnectionIdleTimeoutInSeconds() const { return connectionIdleTimeoutInSeconds_; }


        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_CLIENT_SETTINGS & settings) const;

        Common::ErrorCode FromPublicApi(
            FABRIC_CLIENT_SETTINGS const & settings);

    private:
        std::wstring clientFriendlyName_;
        uint32 partitionLocationCacheLimit_;
        uint32 keepAliveIntervalInSeconds_;
        uint32 serviceChangePollIntervalInSeconds_;
        uint32 connectionInitializationTimeoutInSeconds_;
        uint32 healthOperationTimeoutInSeconds_;
        uint32 healthReportSendIntervalInSeconds_;
        uint32 healthReportRetrySendIntervalInSeconds_;
        uint32 partitionLocationCacheBucketCount_;
        uint32 notificationGatewayConnectionTimeoutInSeconds_;
        uint32 notificationCacheUpdateTimeoutInSeconds_;
        uint32 authTokenBufferSize_;
        uint32 connectionIdleTimeoutInSeconds_;
    };
}
