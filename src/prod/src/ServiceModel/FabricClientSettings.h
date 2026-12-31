// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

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
        static const std::uint32_t DefaultPartitionLocationCacheBucketCount;
        static const std::uint32_t DefaultNotificationGatewayConnectionTimeoutInSeconds;
        static const std::uint32_t DefaultNotificationCacheUpdateTimeoutInSeconds;
        static const std::uint32_t DefaultAuthTokenBufferSize;

    public:
        FabricClientSettings();

        FabricClientSettings(
            std::uint32_t partitionLocationCacheLimit,
            std::uint32_t keepAliveIntervalInSeconds,
            std::uint32_t serviceChangePollIntervalInSeconds,
            std::uint32_t connectionInitializationTimeoutInSeconds,
            std::uint32_t healthOperationTimeoutInSeconds,
            std::uint32_t healthReportSendIntervalInSeconds,
            std::uint32_t connectionIdleTimeoutInSeconds);

        FabricClientSettings(
            std::wstring const & clientFriendlyName,
            std::uint32_t partitionLocationCacheLimit,
            std::uint32_t keepAliveIntervalInSeconds,
            std::uint32_t serviceChangePollIntervalInSeconds,
            std::uint32_t connectionInitializationTimeoutInSeconds,
            std::uint32_t healthOperationTimeoutInSeconds,
            std::uint32_t healthReportSendIntervalInSeconds,
            std::uint32_t healthReportRetrySendIntervalInSeconds,
            std::uint32_t partitionLocationCacheBucketCount,
            std::uint32_t notificationGatewayConnectionTimeoutInSeconds,
            std::uint32_t notificationCacheUpdateTimeoutInSeconds,
            std::uint32_t authTokenBufferSize,
            std::uint32_t connectionIdleTimeoutInSeconds);

        ~FabricClientSettings();

        __declspec(property(get=get_ClientFriendlyName)) std::wstring const & ClientFriendlyName;
        std::wstring const & get_ClientFriendlyName() const { return clientFriendlyName_; }
        void SetClientFriendlyName(std::wstring const & value) { clientFriendlyName_ = value; }

        __declspec(property(get=get_PartitionLocationCacheLimit)) std::uint32_t PartitionLocationCacheLimit;
        std::uint32_t get_PartitionLocationCacheLimit() const { return partitionLocationCacheLimit_; }
        void SetPartitionLocationCacheLimit(std::uint32_t value) { partitionLocationCacheLimit_ = value; }

        __declspec(property(get=get_KeepAliveIntervalInSeconds)) std::uint32_t KeepAliveIntervalInSeconds;
        std::uint32_t get_KeepAliveIntervalInSeconds() const { return keepAliveIntervalInSeconds_; }

        __declspec(property(get=get_ServiceChangePollIntervalInSeconds)) std::uint32_t ServiceChangePollIntervalInSeconds;
        std::uint32_t get_ServiceChangePollIntervalInSeconds() const { return serviceChangePollIntervalInSeconds_; }
        void SetServiceChangePollIntervalInSeconds(std::uint32_t value) { serviceChangePollIntervalInSeconds_ = value; }

        __declspec(property(get=get_ConnectionInitializationTimeoutInSeconds)) std::uint32_t ConnectionInitializationTimeoutInSeconds;
        std::uint32_t get_ConnectionInitializationTimeoutInSeconds() const { return connectionInitializationTimeoutInSeconds_; }

        __declspec(property(get=get_HealthOperationTimeoutInSeconds)) std::uint32_t HealthOperationTimeoutInSeconds;
        std::uint32_t get_HealthOperationTimeoutInSeconds() const { return healthOperationTimeoutInSeconds_; }

        __declspec(property(get=get_HealthReportSendIntervalInSeconds)) std::uint32_t HealthReportSendIntervalInSeconds;
        std::uint32_t get_HealthReportSendIntervalInSeconds() const { return healthReportSendIntervalInSeconds_; }
        void SetHealthReportSendIntervalInSeconds(std::uint32_t value) { healthReportSendIntervalInSeconds_ = value; }

        __declspec(property(get=get_HealthReportRetrySendIntervalInSeconds)) std::uint32_t HealthReportRetrySendIntervalInSeconds;
        std::uint32_t get_HealthReportRetrySendIntervalInSeconds() const { return healthReportRetrySendIntervalInSeconds_; }

        __declspec(property(get=get_PartitionLocationCacheBucketCount)) std::uint32_t PartitionLocationCacheBucketCount;
        std::uint32_t get_PartitionLocationCacheBucketCount() const { return partitionLocationCacheBucketCount_; }
        void SetPartitionLocationCacheBucketCount(std::uint32_t value) { partitionLocationCacheBucketCount_ = value; }

        __declspec(property(get=get_NotificationGatewayConnectionTimeoutInSeconds)) std::uint32_t NotificationGatewayConnectionTimeoutInSeconds;
        std::uint32_t get_NotificationGatewayConnectionTimeoutInSeconds() const { return notificationGatewayConnectionTimeoutInSeconds_; }
        void SetNotificationGatewayConnectionTimeoutInSeconds(std::uint32_t value) { notificationGatewayConnectionTimeoutInSeconds_ = value; }

        __declspec(property(get=get_NotificationCacheUpdateTimeoutInSeconds)) std::uint32_t NotificationCacheUpdateTimeoutInSeconds;
        std::uint32_t get_NotificationCacheUpdateTimeoutInSeconds() const { return notificationCacheUpdateTimeoutInSeconds_; }
        void SetNotificationCacheUpdateTimeoutInSeconds(std::uint32_t value) { notificationCacheUpdateTimeoutInSeconds_ = value; }

        __declspec(property(get=get_AuthTokenBufferSize)) std::uint32_t AuthTokenBufferSize;
        std::uint32_t get_AuthTokenBufferSize() const { return authTokenBufferSize_; }
        void SetAuthTokenBufferSize(std::uint32_t value) { authTokenBufferSize_ = value; }

        __declspec(property(get=get_ConnectionIdleTimeoutInSeconds)) std::uint32_t ConnectionIdleTimeoutInSeconds;
        std::uint32_t get_ConnectionIdleTimeoutInSeconds() const { return connectionIdleTimeoutInSeconds_; }


        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_CLIENT_SETTINGS & settings) const;

        Common::ErrorCode FromPublicApi(
            FABRIC_CLIENT_SETTINGS const & settings);

    private:
        std::wstring clientFriendlyName_;
        std::uint32_t partitionLocationCacheLimit_;
        std::uint32_t keepAliveIntervalInSeconds_;
        std::uint32_t serviceChangePollIntervalInSeconds_;
        std::uint32_t connectionInitializationTimeoutInSeconds_;
        std::uint32_t healthOperationTimeoutInSeconds_;
        std::uint32_t healthReportSendIntervalInSeconds_;
        std::uint32_t healthReportRetrySendIntervalInSeconds_;
        std::uint32_t partitionLocationCacheBucketCount_;
        std::uint32_t notificationGatewayConnectionTimeoutInSeconds_;
        std::uint32_t notificationCacheUpdateTimeoutInSeconds_;
        std::uint32_t authTokenBufferSize_;
        std::uint32_t connectionIdleTimeoutInSeconds_;
    };
}
