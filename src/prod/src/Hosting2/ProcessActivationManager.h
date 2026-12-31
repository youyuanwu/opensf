// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include "Common/Win32Types.h"

namespace Hosting2
{
    class GetContainerInfoRequest;
    class ProcessActivationManager
        : public Common::RootedObject
        , public Common::AsyncFabricComponent
        , public Common::TextTraceComponent<Common::TraceTaskCodes::Hosting>
    {
        DENY_COPY(ProcessActivationManager)

    public:
        ProcessActivationManager(Common::ComponentRoot const & root,
            FabricActivationManager const & activationManager);

        virtual ~ProcessActivationManager();

        _declspec(property(get=get_ProcessActivator)) ProcessActivatorUPtr const & ProcessActivatorObj;
        inline ProcessActivatorUPtr const & get_ProcessActivator() const { return activationManager_.ProcessActivatorObj; }

        _declspec(property(get = get_ContainerActivatorProxy)) IContainerActivatorUPtr const & ContainerActivatorObj;
        inline IContainerActivatorUPtr const & get_ContainerActivatorProxy() const { return containerActivator_; }

        _declspec(property(get = get_ActivationManager)) FabricActivationManager const & ActivationManager;
        inline FabricActivationManager const & get_ActivationManager() const { return activationManager_; }

        _declspec(property(get = get_FirewallSecurityProvider)) FirewallSecurityProviderUPtr const & FirewallSecurityProviderObj;
        inline FirewallSecurityProviderUPtr const & get_FirewallSecurityProvider() const { return firewallProvider_; }

        _declspec(property(get = get_IsSystem)) bool IsSystem;
        inline bool get_IsSystem() const { return isSystem_; }

        void OnContainerTerminated(
            std::wstring const & appServiceId,
            std::wstring const & nodeId,
            std::uint32_t exitCode);

        void OnContainerHealthCheckStatusEvent(std::wstring const & nodeId, std::vector<ContainerHealthStatusInfo> const & healthStatusInfoList);

        void OnContainerActivatorServiceTerminated();

        //this method compares process description object content with the actual limits on cgroup/job object level
        //and returns back all the cpu/memory limits found
        //first vector contains all of the cpu limits on CP level for all CPs
        //second vector containes all of the memory limits
        bool Test_VerifyLimitsEnforced(std::vector<double> & cpuLimitCP, std::vector<std::uint64_t> & memoryLimitCP) const;

        //for each pod, for each container do a docker inspect and verify namespaces, cgroup parent etc
        //vector contains the sizes of container groups
        bool Test_VerifyPods(std::vector<int> & containerGroups) const;

        Common::AsyncOperationSPtr BeginGetOverlayNetworkDefinition(
            std::wstring const & networkName,
            std::wstring const & nodeId,
            std::wstring const & nodeName,
            std::wstring const & nodeIpAddress,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        Common::ErrorCode EndGetOverlayNetworkDefinition(
            Common::AsyncOperationSPtr const & operation,
            OverlayNetworkDefinitionSPtr & networkDefinition);

        Common::AsyncOperationSPtr BeginDeleteOverlayNetworkDefinition(
            std::wstring const & networkName,
            std::wstring const & nodeId,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        Common::ErrorCode EndDeleteOverlayNetworkDefinition(
            Common::AsyncOperationSPtr const & operation);

        Common::AsyncOperationSPtr BeginPublishNetworkTablesRequest(
            std::wstring const & networkName,
            std::wstring const & nodeId,
            Common::TimeSpan const timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent);

        Common::ErrorCode EndPublishNetworkTablesRequest(
            Common::AsyncOperationSPtr const & operation);

    protected:
        virtual Common::AsyncOperationSPtr OnBeginOpen(
            Common::TimeSpan,
            Common::AsyncCallback const &, 
            Common::AsyncOperationSPtr const &);
        virtual Common::ErrorCode OnEndOpen(Common::AsyncOperationSPtr const &);


        virtual Common::AsyncOperationSPtr OnBeginClose(
            Common::TimeSpan,
            Common::AsyncCallback const & , 
            Common::AsyncOperationSPtr const &);
        virtual Common::ErrorCode OnEndClose(Common::AsyncOperationSPtr const &);

        virtual void OnAbort();

    private:  
        Common::ErrorCode CheckAddParentProcessMonitoring(
            std::uint32_t parentId,
            std::wstring const & nodeId,
            std::wstring const & callbackAddress,
            std::uint64_t nodeInstanceId);

        void OnParentProcessTerminated(
            std::uint32_t parentId,
            std::wstring const & nodeId,
            Common::ErrorCode const & waitResult,
            std::uint64_t nodeInstanceId);

        void OnApplicationServiceTerminated(
            std::uint32_t processId,
            Common::DateTime const & startTime,
            Common::ErrorCode const & waitResult,
            std::uint32_t exitCode,
            std::wstring const & parentId,
            std::wstring const & appServiceId,
            std::wstring const & exePath);

        void RegisterIpcRequestHandler();
        void UnregisterIpcRequestHandler();

        Common::ErrorCode TerminateAndCleanup(std::wstring const & nodeId, std::uint32_t processId, std::uint64_t nodeInstanceId);

        void CleanupPortAclsForNode(std::wstring const & nodeId);

        void ProcessIpcMessage(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessActivateProcessRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessDeactivateProcessRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void SendDeactivateProcessReply(
            std::wstring const & appServiceId,
            Common::ErrorCode const & error,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

         void ProcessTerminateProcessRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

       void ProcessRegisterClientRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

       void SendRegisterClientReply(
           Common::ErrorCode const & error,
           /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessConfigureSecurityPrincipalRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void SendConfigureSecurityPrincipalReply(
            std::vector<SecurityPrincipalInformationSPtr> const &,
            Common::ErrorCode const &,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

         void ProcessConfigureResourceACLsRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

          void ProcessConfigureEndpointSecurityRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessUnregisterActivatorClientRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessFabricUpgradeRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessCreateSymbolicLinkRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessConfigureSharedFolderRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessConfigureSMBShareRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessConfigureContainerCertificateExportRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessCleanupContainerCertificateExportRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessDownloadContainerImagesMessage(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessDeleteContainerImagesMessage(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessGetContainerInfoMessage(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessGetResourceUsage(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessGetImagesMessage(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessConfigureNodeForDnsServiceMessage(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessAssignIPAddressesRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessManageOverlayNetworkResourcesRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessUpdateOverlayNetworkRoutesRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessGetDeployedNetworkCodePackagesRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessGetDeployedNetworksRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessSetupContainerGroupRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void ProcessConfigureEndpointCertificatesAndFirewallPolicyRequest(
            /* [in] */ Transport::Message & message,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void SendFabricActivatorOperationReply(
            Common::ErrorCode const & error,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void SendCleanupApplicationPrincipalsReply(
            Common::ErrorCode const & error,
            std::vector<std::wstring> const & deletedAppIds, 
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        void SendConfigureContainerCertificateExportReply(
            Common::ErrorCode const & error,
            std::map<std::wstring, std::wstring> certificatePaths,
            std::map<std::wstring, std::wstring> certificatePasswordPaths,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

#if defined(PLATFORM_UNIX)
        void SendDeleteApplicationFoldersReply(
            Common::ErrorCode const & error,
            std::vector<std::wstring> const & deletedAppFolders,
            /* [in] */ Transport::IpcReceiverContextUPtr & context);

        Common::ErrorCode CopyAndACLPEMFromStore(
             std::wstring const & x509FindValue,
             std::wstring const & x509StoreName,
             std::wstring const & destinationPath,
             std::vector<std::wstring> const & machineAccountNameForACL,
             /* [out] */ std::wstring & privateKeyPath);
#endif
       void FinishFabricUpgradeRequest(Common::AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously);

       void FinishSendServiceTerminationMessage(Common::AsyncOperationSPtr const & operation, bool expectedCompletedSynchronously);
       void OnActivateServiceCompleted(Common::AsyncOperationSPtr const & operation);
       void OnDeactivateServiceCompleted(Common::AsyncOperationSPtr const & operation);
       void OnContainerImagesOperationCompleted(Common::AsyncOperationSPtr const & operation, bool isDeleteOperation);
       void OnContainerGroupSetupCompleted(Common::AsyncOperationSPtr const & operation);
       void OnGetContainerInfoOperationCompleted(Common::AsyncOperationSPtr const & operation);
       void OnGetResourceUsageComplete(Common::AsyncOperationSPtr const & operation, bool expectedCompletedSynhronously);
       void OnGetImagesCompleted(Common::AsyncOperationSPtr const & operation, bool expectedCompletedSynhronously);
       void OnContainerEngineTerminated(std::uint32_t exitCode, std::uint32_t continuousFailureCount, Common::TimeSpan const& nextStartTime);
       Common::ErrorCode CopyAndACLCertificateFromDataPackage(
           std::wstring const & dataPackageName,
           std::wstring const & dataPackageVersion,
           std::wstring const & relativePath,
           std::wstring const & destinationPath,
           std::vector<std::wstring> const & machineAccountNamesForACL);

       Common::ErrorCode ConfigureFolderACLs(
           std::vector<std::wstring> const & applicationFolders,
           std::uint32_t accessMask,
           std::vector<std::wstring> const & sids,
           Common::TimeoutHelper const & timeoutHelper);

       void ProcessRemoveApplicationGroupRequest(
           /* [in] */ Transport::Message & message,
           /* [in] */ Transport::IpcReceiverContextUPtr & context);

#if defined(PLATFORM_UNIX)
       void ProcessDeleteApplicationFolderRequest(
           /* [in] */ Transport::Message & message,
           /* [in] */ Transport::IpcReceiverContextUPtr & context);
#endif

       bool IsRequestorRegistered(std::wstring const & requestorId);

#if defined(PLATFORM_UNIX)
       void UnmapClearContainerVolumes(ApplicationServiceSPtr const & appService);
       void OnUnmapAllVolumesCompleted(
           Common::AsyncOperationSPtr const & operation,
           bool expectedCompletedSynchronously);
#endif

       void SendApplicationServiceTerminationNotification(
           std::wstring const & parentId,
           std::wstring const & appServiceId,
           std::uint32_t exitCode,
           Common::ActivityDescription const & activityDescription,
           bool isRootContainer);
       void SendApplicationServiceTerminationNotification(
           Common::ActivityDescription const & activityDescription,
           std::wstring const & parentId,
           std::vector<std::wstring> const & appServiceIds,
           std::uint32_t exitCode,
           bool isRootContainer);

       void SendContainerHealthCheckStatusNotification(
           std::wstring const & nodeId,
           std::vector<ContainerHealthStatusInfo> const & healthStatusInfoList);
       void FinishSendContainerHealthCheckStatusMessage(
           Common::AsyncOperationSPtr const & operation, 
           bool expectedCompletedSynchronously);

       Common::ErrorCode ConfigureCertificateACLs(
           std::vector<CertificateAccessDescription> const &,
           Common::TimeoutHelper const & );    

       void OnTerminateServicesCompleted(Common::AsyncOperationSPtr const&);

       Common::ErrorCode ConfigureEndpointCertificates(
           std::vector<EndpointCertificateBinding> const & endpointCertificateBindings,
           std::wstring const & servicePackageId,
           bool cleanUp,
           std::wstring const & nodeId);

       Common::ErrorCode ProcessActivationManager::ConfigureFirewallPolicy(
           bool removeRule,
           std::wstring const & servicePackageId,
           std::vector<Common::Win32Long> const & ports,
           std::uint64_t nodeInstanceId);

       void ScheduleTimerForStats(Common::TimeSpan const& timeSpan);
       void PostStatistics(Common::TimerSPtr const & timer);

       void SendDockerProcessTerminationNotification(std::uint32_t exitCode, std::uint32_t continuousFailureCount, Common::TimeSpan const& nextStartTime);
       void FinishSendDockerProcessTerminationNotification(
           Common::AsyncOperationSPtr const & operation,
           bool expectedCompletedSynchronously);

    private:

        FabricActivationManager const & activationManager_;
  
        bool isSystem_;

        ApplicationServiceMapSPtr applicationServiceMap_;
        SecurityIdentityMap<ActivatorRequestorSPtr> requestorMap_;

        SecurityPrincipalsProviderUPtr principalsProvider_;
        HttpEndpointSecurityProviderUPtr endpointProvider_;
        CrashDumpConfigurationManagerUPtr crashDumpConfigurationManager_;
        FirewallSecurityProviderUPtr firewallProvider_;
        IContainerActivatorUPtr containerActivator_;

        Common::RwLock lock_;
        Common::RwLock registryAccessLock_;

        Common::TimerSPtr statisticsIntervalTimerSPtr_;

        class OpenAsyncOperation;
        class CloseAsyncOperation;
        class DeactivateServiceAsyncOperation;
        class ActivateServiceAsyncOperation;
        class NotifyServiceTerminationAsyncOperation;
        class FabricUpgradeAsyncOperation;
        class DownloadContainerImagesAsyncOperation;
        class DeleteContainerImagesAsyncOperation;
        class ActivateContainerGroupRootAsyncOperation;
        class TerminateServicesAsyncOperation;
        class GetContainerInfoAsyncOperation;
        class NotifyContainerHealthCheckStatusAsyncOperation;
        class GetResourceUsageAsyncOperation;
        class GetImagesAsyncOperation;
        class NotifyDockerProcessTerminationAsyncOperation;
        class GetOverlayNetworkDefinitionAsyncOperation;
        class DeleteOverlayNetworkDefinitionAsyncOperation;
        class PublishNetworkTablesAsyncOperation;

        friend class ApplicationService;
        friend class ActivatorRequestor;
    };
}