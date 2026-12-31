// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <atomic>

namespace Reliability
{
    namespace FailoverManagerComponent
    {
        typedef std::shared_ptr<CacheEntry<ApplicationInfo>> ApplicationEntrySPtr;

        typedef std::function<bool(ServiceInfoSPtr const &)> const ServiceCacheFilter;

        class ServiceCache
        {
            DENY_COPY(ServiceCache);
        public:
            ServiceCache(
                FailoverManager& fm,
                FailoverManagerStore& fmStore,
                InstrumentedPLB & plb,
                std::vector<ApplicationInfoSPtr> const & applications,
                std::vector<ServiceTypeSPtr> const & serviceTypes,
                std::vector<ServiceInfoSPtr> const & services);

            void Close();

            void StartPeriodicTask();

            Common::ErrorCode GetServiceDescription(std::wstring const& serviceName, /* [out] */ ServiceDescription & serviceDescription) const;

            Common::ErrorCode GetFMServiceForGFUMTransfer(/* [out] */ ServiceInfoSPtr & serviceInfo) const;

            void GetServices(std::vector<ServiceInfoSPtr> & services) const;
            ServiceInfoSPtr GetService(std::wstring const& serviceName) const;
            bool ServiceExists(std::wstring const& serviceName) const;
            void GetServiceQueryResults(ServiceCacheFilter const & filter, /* [out] */ std::vector<ServiceModel::ServiceQueryResult> & serviceResults) const;
            void GetServiceGroupMemberQueryResults(ServiceCacheFilter const & filter, /* [out] */ std::vector<ServiceModel::ServiceGroupMemberQueryResult> & serviceGroupResults) const;

            void GetServiceTypes(std::vector<ServiceTypeSPtr> & serviceTypes) const;
            ServiceTypeSPtr GetServiceType(ServiceModel::ServiceTypeIdentifier const& serviceTypeId) const;

            void CleanupServiceTypesAndApplications();

            void CompleteServiceUpdateAsync(std::wstring const& serviceName, std::uint64_t serviceInstance, std::uint64_t updateVersion);

            // Removes this as well all previous instances of the node from block lists.
            Common::ErrorCode RemoveFromDisabledNodes(std::uint64_t sequenceNumber, Federation::NodeId const& nodeId);

            void GetApplications(std::vector<ApplicationInfoSPtr> & applications) const;
            ApplicationInfoSPtr GetApplication(ServiceModel::ApplicationIdentifier const& applicationId) const;

            Common::ErrorCode CreateService(
                ServiceDescription && serviceDescription,
                std::vector<ConsistencyUnitDescription> && consistencyUnitDescriptions,
                bool isCreateFromRebuild,
                bool isServiceUpdateNeeded = false);

            Common::AsyncOperationSPtr BeginCreateService(
                ServiceDescription && serviceDescription,
                std::vector<ConsistencyUnitDescription> && consistencyUnitDescriptions,
                bool isCreateFromRebuild,
                bool isServiceUpdateNeeded,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& parent);
            Common::ErrorCode EndCreateService(Common::AsyncOperationSPtr const& operation);

            Common::ErrorCode CreateServiceDuringRebuild(
                ServiceDescription && serviceDescription,
                std::vector<ConsistencyUnitDescription> && consistencyUnitDescriptions,
                bool isServiceUpdateNeeded = false);

            Common::ErrorCode CreateTombstoneService();

            Common::ErrorCode UpdateService(ServiceDescription && serviceDescription);
            void ProcessNodeUpdateServiceReply(NodeUpdateServiceReplyMessageBody const& body, Federation::NodeInstance const& from);

            Common::AsyncOperationSPtr BeginDeleteService(
                std::wstring const& serviceName,
                bool const isForce,
                std::uint64_t serviceInstance,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& parent);
            Common::ErrorCode EndDeleteService(Common::AsyncOperationSPtr const& operation);

            void MarkServiceAsToBeDeletedAsync(std::wstring const& serviceName, std::uint64_t serviceInstance);
            void MarkServiceAsDeletedAsync(std::wstring const& serviceName, std::uint64_t serviceInstance);

            Common::AsyncOperationSPtr BeginCreateApplication(
                ServiceModel::ApplicationIdentifier const& applicationId,
                std::uint64_t instanceId,
                Common::NamingUri const & applicationName,
                std::uint64_t updateId,
                ApplicationCapacityDescription const& applicationCapacity,
                ServiceModel::ServicePackageResourceGovernanceMap const& rgDescription,
                ServiceModel::CodePackageContainersImagesMap const& cpContainersImages,
                Common::StringCollection networks,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& state);

            Common::ErrorCode EndCreateApplication(Common::AsyncOperationSPtr const& operation);

            Common::AsyncOperationSPtr BeginDeleteApplication(
                ServiceModel::ApplicationIdentifier const& applicationId,
                std::uint64_t instanceId,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& parent);
            Common::ErrorCode EndDeleteApplication(Common::AsyncOperationSPtr const& operation);

            Common::AsyncOperationSPtr BeginProcessServiceTypeNotification(
                std::vector<ServiceTypeInfo> && incomingInfos,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& state);
            Common::ErrorCode EndProcessServiceTypeNotification(
                Common::AsyncOperationSPtr const& operation,
                /* [out] */ std::vector<ServiceTypeInfo> & processedInfos);

            Common::AsyncOperationSPtr BeginUpdateService(
                ServiceDescription && serviceDescription,
                std::vector<ConsistencyUnitDescription> && added,
                std::vector<ConsistencyUnitDescription> && removed,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& state);
            Common::ErrorCode EndUpdateService(Common::AsyncOperationSPtr const& operation);

            Common::AsyncOperationSPtr BeginUpdateSystemService(
                std::wstring && serviceName,
                Naming::ServiceUpdateDescription && serviceUpdateDescription,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& state);
            Common::ErrorCode EndUpdateSystemService(Common::AsyncOperationSPtr const& operation);

            Common::AsyncOperationSPtr BeginUpdateApplication(
                ServiceModel::ApplicationIdentifier const & applicationId,
                std::uint64_t updateId,
                ApplicationCapacityDescription const& capacityDescription,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& state);
            Common::AsyncOperationSPtr BeginUpdateApplication(
                LockedApplicationInfo && lockedAppInfo,
                ApplicationInfoSPtr && newAppInfo,
                bool isPlbUpdateNeeded,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& state);
            Common::ErrorCode EndUpdateApplication(Common::AsyncOperationSPtr const& operation);

            Common::AsyncOperationSPtr BeginUpdateServiceTypes(
                std::vector<ServiceModel::ServiceTypeIdentifier> && serviceTypes,
                std::uint64_t sequenceNumber,
                Federation::NodeId const& nodeId,
                ServiceTypeUpdateKind::Enum serviceTypeUpdateEvent,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& state);
            Common::ErrorCode EndUpdateServiceTypes(Common::AsyncOperationSPtr const& operation);

            Common::AsyncOperationSPtr BeginRemoveFromDisabledNodes(
                std::uint64_t sequenceNumber,
                Federation::NodeId const& nodeId,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& state);
            Common::ErrorCode EndRemoveFromDisabledNodes(Common::AsyncOperationSPtr const& operation);

            Common::AsyncOperationSPtr BeginProcessPLBSafetyCheck(
                ServiceModel::ApplicationIdentifier && appId,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& state);
            Common::ErrorCode EndProcessPLBSafetyCheck(
                Common::AsyncOperationSPtr const& operation);

            Common::AsyncOperationSPtr BeginProcessUpgrade(
                UpgradeApplicationRequestMessageBody && requestBody,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& state);
            Common::ErrorCode EndProcessUpgrade(
                Common::AsyncOperationSPtr const& operation,
                /* [out] */ UpgradeApplicationReplyMessageBody & replyBody);

            void UpdateUpgradeProgressAsync(
                ApplicationInfo const& appInfo,
                std::map<Federation::NodeId, NodeUpgradeProgress> && pendingNodes,
                std::map<Federation::NodeId, std::pair<NodeUpgradeProgress, NodeInfoSPtr>> && readyNodes,
                std::map<Federation::NodeId, NodeUpgradeProgress> && waitingNodes,
                bool isUpgradeNeededOnCurrentUD,
                bool isCurrentDomainComplete);

            void CompleteUpgradeAsync(LockedApplicationInfo & lockedAppInfo);

            bool UpdateServicePackageVersionInstanceAsync(LockedApplicationInfo & lockedAppInfo);

            Common::ErrorCode ProcessUpgradeReply(ServiceModel::ApplicationIdentifier const & applicationId, std::uint64_t instanceId, Federation::NodeInstance const & from);

            bool GetTargetVersion(
                ServiceModel::ServicePackageIdentifier const & packageId,
                std::wstring const & upgradeDomain,
                ServiceModel::ServicePackageVersionInstance & versionInstance) const;

            void AddServiceContexts() const;
            void AddApplicationUpgradeContexts(std::vector<BackgroundThreadContextUPtr> & contexts) const;

            Common::AsyncOperationSPtr BeginAddFailoverUnitId(
                std::wstring const& serviceName,
                FailoverUnitId const& failoverUnitId,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& state);
            Common::ErrorCode EndAddFailoverUnitId(Common::AsyncOperationSPtr const& operation);

            void SetFailoverUnitIdsAsync(std::wstring const& serviceName, std::uint64_t serviceInstance, std::set<FailoverUnitId> && failoverUnitIds);

            Common::ErrorCode IterateOverFailoverUnits(std::wstring const& serviceName, std::function<Common::ErrorCode(LockedFailoverUnitPtr &)> const& func) const;
            Common::ErrorCode IterateOverFailoverUnits(std::wstring const& serviceName, std::function<bool(FailoverUnitId const&)> const& filter, std::function<Common::ErrorCode(LockedFailoverUnitPtr &)> const& func) const;

            FABRIC_SEQUENCE_NUMBER GetNextHealthSequence();

            static ServiceDescription GetFMServiceDescription();
            static ServiceDescription GetTombstoneServiceDescription();

            void FinishRemoveService(LockedServiceInfo & lockedServiceInfo, std::int64_t commitDuration);
            void FinishRemoveServiceType(LockedServiceType & lockedServiceType, std::int64_t commitDuration);
            void FinishRemoveApplication(LockedApplicationInfo & lockedApplicationInfo, std::int64_t commitDuration, std::int64_t plbDuration);

            class CreateServiceAsyncOperation;
            class DeleteServiceAsyncOperation;
            class ProcessUpgradeAsyncOperation;
            class ProcessPLBSafetyCheckAsyncOperation;
            class RepartitionServiceAsyncOperation;

        private:

            class RemoveFromDisabledNodesAsyncOperation;
            class ServiceTypeNotificationAsyncOperation;
            class UpdateServiceTypesAsyncOperation;

            typedef std::shared_ptr<CacheEntry<ServiceInfo>> ServiceEntrySPtr;
            typedef std::shared_ptr<CacheEntry<ServiceType>> ServiceTypeEntrySPtr;
            ServiceInfoSPtr GetServiceCallerHoldsLock(std::wstring const& serviceName) const;
            ServiceTypeSPtr GetServiceTypeCallerHoldsLock(ServiceModel::ServiceTypeIdentifier const& serviceTypeId) const;
            ApplicationInfoSPtr GetApplicationCallerHoldsLock(ServiceModel::ApplicationIdentifier const& applicationId) const;

            void InternalUpdateServiceInfoCache(LockedServiceInfo & lockedServiceInfo, ServiceInfoSPtr && newServiceInfo, std::int64_t commitDuration, std::int64_t plbDuration);

            void PostUpdateApplication(
                LockedApplicationInfo & lockedApplication,
                ApplicationInfoSPtr && newApplication,
                std::int64_t commitDuration,
                std::int64_t plbDuration,
                Common::ErrorCode error,
                bool isPlbUpdated);

            void UpdateApplicationAsync(LockedApplicationInfo && lockedAppInfo, ApplicationInfoSPtr && newAppInfo, bool isPlbUpdateNeeded);

            Common::AsyncOperationSPtr BeginRepartitionService(
                ServiceDescription && serviceDescription,
                std::vector<ConsistencyUnitDescription> && added,
                std::vector<ConsistencyUnitDescription> && removed,
                LockedServiceInfo && lockedServiceInfo,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& parent);
            Common::ErrorCode EndRepartitionService(Common::AsyncOperationSPtr const& operation);

            Common::AsyncOperationSPtr BeginInternalUpdateServiceInfo(
                LockedServiceInfo && lockedServiceInfo,
                ServiceInfoSPtr && newServiceInfo,
                bool isPlbUpdateNeeded,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& state);
            Common::ErrorCode EndInternalUpdateServiceInfo(Common::AsyncOperationSPtr const& operation);

            Common::AsyncOperationSPtr ServiceCache::BeginUpdateServiceType(
                ServiceTypeEntrySPtr const& serviceTypeEntry,
                std::uint64_t sequenceNumber,
                Federation::NodeId const& nodeId,
                ServiceTypeUpdateKind::Enum serviceTypeUpdateEvent,
                Common::AsyncCallback const& callback,
                Common::AsyncOperationSPtr const& state);
            Common::ErrorCode EndUpdateServiceType(Common::AsyncOperationSPtr const& operation);

            Common::ErrorCode GetLockedService(std::wstring const& serviceName, /* [out] */ LockedServiceInfo & lockedServiceInfo) const;
            Common::ErrorCode CreateOrGetLockedService(
                ServiceDescription const& serviceDescription,
                ServiceTypeSPtr const& serviceType,
                FABRIC_SEQUENCE_NUMBER healthSequence,
                bool isServiceUpdateNeeded,
                /* [out] */ LockedServiceInfo & lockedServiceInfo,
                /* [out] */ bool & isNewService);

            Common::ErrorCode GetLockedServiceType(ServiceModel::ServiceTypeIdentifier const& serviceTypeId, /* [out] */ LockedServiceType & lockedServiceType) const;
            Common::ErrorCode CreateOrGetLockedServiceType(
                ServiceModel::ServiceTypeIdentifier const& serviceTypeId,
                ApplicationEntrySPtr const& applicationEntry,
                /* [out] */ LockedServiceType & lockedServiceType,
                /* [out] */ bool & isNewServiceType);

            Common::ErrorCode GetLockedApplication(ServiceModel::ApplicationIdentifier const& applicationId, /* [out] */ LockedApplicationInfo & lockedApplication) const;
            Common::ErrorCode CreateOrGetLockedApplication(
                ServiceModel::ApplicationIdentifier const& applicationId,
                Common::NamingUri const& applicationName,
                std::uint64_t instanceId,
                std::uint64_t updateId,
                ApplicationCapacityDescription const& capacityDescription,
                ServiceModel::ServicePackageResourceGovernanceMap const& rgDescription,
                ServiceModel::CodePackageContainersImagesMap const& cpContainersImages,
                /* [out] */ LockedApplicationInfo & lockedApplication,
                /* [out] */ bool & isNewApplication);

            Common::ErrorCode PLBUpdateService(ServiceInfo const& serviceInfo, /* [out] */ std::int64_t & plbElapsedMilliseconds, bool forceUpdate = false);
            void PLBDeleteService(std::wstring const& serviceName, /* [out] */ std::int64_t & plbElapsedMilliseconds);

            void PLBUpdateServiceType(ServiceType const& serviceType, /* [out] */ std::int64_t & plbElapsedMilliseconds);
            void PLBDeleteServiceType(std::wstring const& serviceTypeName, /* [out] */ std::int64_t & plbElapsedMilliseconds);

            Common::ErrorCode PLBUpdateApplication(ApplicationInfo & applicationInfo, /* [out] */ std::int64_t & plbElapsedMilliseconds, bool forceUpdate = false);
            void PLBDeleteApplication(Common::NamingUri const& applicationName, /* [out] */ std::int64_t & plbElapsedMilliseconds, bool forceUpdate = false);

            void InitializeHealthState();
            void ReportServiceHealth(ServiceInfoSPtr const & serviceInfo, Common::ErrorCode error, FABRIC_SEQUENCE_NUMBER healthSequence = FABRIC_INVALID_SEQUENCE_NUMBER);

            void Trace(ServiceCounts counts) const;

            FailoverManager& fm_;
            FailoverManagerStore& fmStore_;
            InstrumentedPLB & plb_;

            std::map<std::wstring, ServiceEntrySPtr> services_;
            std::map<ServiceModel::ServiceTypeIdentifier, ServiceTypeEntrySPtr> serviceTypes_;
            std::map<ServiceModel::ApplicationIdentifier, ApplicationEntrySPtr> applications_;

            FABRIC_SEQUENCE_NUMBER ackedSequence_;
            std::atomic<FABRIC_SEQUENCE_NUMBER> healthSequence_;
            FABRIC_SEQUENCE_NUMBER initialSequence_;
            FABRIC_SEQUENCE_NUMBER invalidateSequence_;
            bool healthInitialized_;

            bool closed_;

            MUTABLE_RWLOCK(FM.ServiceCache, lock_);

            size_t nextServiceTraceIndex_;
            void TraceServices();
        };
    }
}