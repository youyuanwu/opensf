set( LINUX_SOURCES
    ../ActivateContainerRequest.cpp
    ../ActivateContainerReply.cpp
    ../DeactivateContainerRequest.cpp
    ../ContainerOperationReply.cpp
    ../ComHostingSettingsResult.cpp
    ../RegisterContainerActivatorServiceRequest.cpp
    ../RegisterContainerActivatorServiceReply.cpp
    ../ContainerActivatorServiceAgent.cpp
    ../ContainerActivatorServiceConfig.cpp
    ../InvokeContainerApiRequest.cpp
    ../InvokeContainerApiReply.cpp
    ../ActivateCodePackageReply.cpp
    ../ActivateCodePackageRequest.cpp
    ../ActivateHostedServiceRequest.cpp
    ../ActivateProcessReply.cpp
    ../ActivateProcessRequest.cpp
    ../Activator.cpp
    ../ActivatorRequestor.cpp
    ../Application.cpp
    ../ApplicationEnvironmentContext.cpp
    ../ApplicationHostActivationTable.cpp
    ../ApplicationHostContainer.cpp
    ../ApplicationHostContext.cpp
    ../ApplicationHost.cpp
    ../ApplicationHostIsolationContext.cpp
    ../ApplicationHostManager.cpp
    ../GuestServiceTypeHostManager.cpp
    ../ApplicationHostProxy.cpp
    ../ApplicationHostRegistration.cpp
    ../ApplicationHostRegistrationStatus.cpp
    ../ApplicationHostRegistrationTable.cpp
    ../ApplicationHostType.cpp
    ../ApplicationManager.cpp
    ../ApplicationMap.cpp
    ../ApplicationPrincipals.cpp
    ../ApplicationService.cpp
    ../ApplicationServiceMap.cpp
    ../AssignIpAddressesReply.cpp
    ../AssignIpAddressesRequest.cpp
    ../BuiltinServiceAccount.cpp
    ../CertificateAccessDescription.cpp
    ../CertificateAclingManager.cpp
    ../CleanupApplicationPrincipalsReply.cpp
    ../CleanupSecurityPrincipalRequest.cpp
    ../ClearContainerHelper.cpp
    ../CodePackageActivationContext.cpp
    ../CodePackageActivationId.cpp
    ../CodePackageContext.cpp
    ../CodePackage.cpp
    ../CodePackageInstance.cpp
    ../CodePackageRuntimeInformation.cpp
    ../CodePackageTerminationNotificationRequest.cpp
    ../ComCodePackageActivationContext.cpp
    ../ComCodePackage.cpp
    ../ComConfigPackage.cpp
    ../ComDataPackage.cpp
    ../ComFabricNodeContextResult.cpp
    ../ComFabricRuntime.cpp
    ../ComProxyCodePackageHost.cpp
    ../ComProxyStatefulServiceFactory.cpp
    ../ComProxyStatelessServiceFactory.cpp
    ../ConfigureCertificateACLsRequest.cpp
    ../ConfigureCrashDumpReply.cpp
    ../ConfigureCrashDumpRequest.cpp
    ../ConfigureEndpointBindingAndFirewallPolicyRequest.cpp
    ../ConfigureContainerCertificateExportRequest.cpp
    ../CleanupContainerCertificateExportRequest.cpp
    ../ConfigureContainerCertificateExportReply.cpp
    ../ConfigureEndpointSecurityRequest.cpp
    ../ConfigureNodeForDnsService.cpp
    ../ConfigureNodeForDnsServiceRequest.cpp
    ../ConfigureSecurityPrincipalReply.cpp
    ../ConfigureSecurityPrincipalRequest.cpp
    ../ConfigureSharedFolderACLRequest.cpp
    ../ConfigureSMBShareRequest.cpp
    ../Constants.cpp
    ../ContainerEventTracker.cpp
    ../ContainerActivator.cpp
    ../ContainerApiResult.cpp
    ../ContainerEventConfig.cpp
    ../ContainerConfig.cpp
    ../ContainerConfigHelper.cpp
    ../VolumeMapper.cpp
    ../ContainerHelper.cpp
    ../ContainerHostConfig.cpp
    ../ContainerLogDriverConfig.cpp
    ../ContainerStats.cpp
    ../ContainerNetworkOperations.cpp
    ../CrashDumpConfigurationManager.cpp
    ../CrashDumpProvider.cpp
    ../CreateSymbolicLinkRequest.cpp
    ../ApplicationHostCodePackageOperationRequest.cpp
    ../ApplicationHostCodePackageOperationReply.cpp
    ../ApplicationHostCodePackageActivator.cpp
    ../SingleCodePackageApplicationHostCodePackageActivator.cpp
    ../InProcessApplicationHostCodePackageActivator.cpp
    ../ComApplicationHostCodePackageActivator.cpp
    ../ComGuestServiceCodePackageActivationManager.cpp
    ../CodePackageEventNotificationRequest.cpp
    ../CodePackageEventNotificationReply.cpp
    ../DeactivateCodePackageReply.cpp
    ../DeactivateCodePackageRequest.cpp
    ../DeactivateHostedServiceRequest.cpp
    ../DeactivateProcessReply.cpp
    ../DeactivateProcessRequest.cpp
    ../Deactivator.cpp
    ../DeleteFolderRequest.cpp
    ../DeleteApplicationFoldersReply.cpp
    ../DeleteContainerImagesRequest.cpp
    ../DeletionManager.cpp
    ../DisableNodeRequest.cpp
    ../DomainUser.cpp
    ../DockerProcessManager.cpp
    ../DockerProcessTerminatedNotification.cpp
    ../DockerUtilities.cpp
    ../DownloadContainerImagesRequest.cpp
    ../ImageCacheManager.cpp
    ../DownloadManager.cpp
    ../DnsServiceEnvironmentManager.cpp
    ../EnableNodeRequest.cpp
    ../EndpointCertificateBinding.cpp
    ../EndpointProvider.cpp
    ../EndpointResource.cpp
    ../EnvironmentManager.cpp
    ../EnvironmentResource.cpp
    ../EventDispatcher.cpp
    ../FabricActivationManager.cpp
    ../FabricActivatorClient.cpp
    ../FabricHostConfig.cpp
    ../FabricHostOperationReply.cpp
    ../FabricNodeContext.cpp
    ../FabricNodeContextResult.cpp
    ../FabricRestartManager.cpp
    ../FabricRuntimeContext.cpp
    ../FabricRuntimeImpl.cpp
    ../FabricRuntimeManager.cpp
    ../FabricUpgradeImpl.cpp
    ../FabricUpgradeManager.cpp
    ../FabricUpgradeRequest.cpp
    ../FinishRegisterApplicationHostReply.cpp
    ../FinishRegisterApplicationHostRequest.cpp
    ../FirewallSecurityProvider.cpp
    ../GetFabricProcessSidReply.cpp
    ../GetNetworkDeployedPackagesRequest.cpp
    ../GetNetworkDeployedPackagesReply.cpp
    ../GetDeployedNetworksRequest.cpp
    ../GetDeployedNetworksReply.cpp
    ../HostedServiceActivationManager.cpp
    ../HostedService.cpp
    ../HostedServiceInstance.cpp
    ../HostedServiceMap.cpp
    ../HostedServiceParameters.cpp
    ../HostingConfig.cpp
    ../HostingHealthManager.cpp
    ../HostingQueryManager.cpp
    ../HostingSubsystem.cpp
    ../HostingTraces.cpp
    ../HttpEndpointSecurityProvider.cpp
    ../InvalidLeaseReplyBody.cpp
    ../IPAddressProvider.cpp
    ../IPHelper.cpp
    ../IPAM.cpp
    ../IPAMLinux.cpp
    ../FlatIPConfiguration.cpp
    ../ReservationManager.cpp
    ../LeaseMonitor.cpp
    ../LocalUser.cpp
    ../LogCollectionProviderFactory.cpp
    ../MACHelper.cpp
    ../ManageOverlayNetworkAction.cpp
    ../ManageOverlayNetworkResourcesReply.cpp 
    ../ManageOverlayNetworkResourcesRequest.cpp
    ../MultiCodePackageApplicationHost.cpp
    ../MultiCodePackageApplicationHostProxy.cpp
    ../NatIPAM.cpp
    ../NatIpAddressProvider.cpp
    ../NetworkConfig.cpp
    ../NetworkIPAM.cpp
    ../NetworkIPAMConfig.cpp
    ../NetworkPluginProcessManager.cpp
    ../NetworkContextType.cpp
    ../NetworkInventoryAgent.cpp
    ../NetworkPluginProcessManager.cpp
    ../NodeDisabledNotification.cpp
    ../NodeEnabledNotification.cpp
    ../NodeEnvironmentManager.cpp
    ../NodeHostClosedEventArgs.cpp
    ../NodeRestartManagerClient.cpp
    ../NonActivatedApplicationHost.cpp
    ../OperationStatus.cpp
    ../OperationStatusMap.cpp
    ../OverlayNetworkRoutingInformation.cpp
    ../OverlayNetworkContainerParameters.cpp
    ../OverlayNetworkDefinition.cpp
    ../OverlayNetworkPluginOperationsLinux.cpp
    ../OverlayNetworkPlugin.cpp
    ../OverlayNetworkDriver.cpp
    ../OverlayNetworkManager.cpp
    ../OverlayNetworkResource.cpp
    ../OverlayNetworkRoute.cpp
    ../OverlayNetworkResourceProvider.cpp
    ../OverlayNetworkReservationManager.cpp
    ../OverlayIPAM.cpp
    ../PendingOperationMap.cpp
    ../PortAclMap.cpp
    ../PortAclRef.cpp
    ../portcertref.cpp
    ../PrincipalsProviderContext.cpp
    ../PrincipalsProvider.cpp
    ../ProcessActivationContext.Linux.cpp
    ../ProcessActivationManager.cpp
    ../ProcessActivator.Linux.cpp
    ../ProcessConsoleRedirector.Linux.cpp
    ../RegisterFabricActivatorClientReply.cpp
    ../RegisterFabricActivatorClientRequest.cpp
    ../RegisterFabricRuntimeReply.cpp
    ../RegisterFabricRuntimeRequest.cpp
    ../RegisterServiceTypeReply.cpp
    ../RegisterServiceTypeRequest.cpp
    ../RepositoryAuthConfig.cpp
    ../RunAsConfig.cpp
    ../RuntimeRegistration.cpp
    ../RuntimeRegistrationTable.cpp
    ../RuntimeSharingHelper.cpp
    ../SecurityGroup.cpp
    ../SecurityIdentityMap.cpp
    ../SecurityPrincipalInformation.cpp
    ../SecurityPrincipalsProvider.cpp
    ../SecurityUser.cpp
    ../ServiceAccount.cpp
    ../ServiceFactoryManager.cpp
    ../ServiceFactoryRegistration.cpp
    ../ServiceFactoryRegistrationTable.cpp
    ../ServicePackageContext.cpp
    ../ServicePackage.cpp
    ../ServicePackageEnvironmentContext.cpp
    ../ServicePackageMap.cpp
    ../ServicePackageOperation.cpp
    ../ServicePackageInstanceOperation.cpp
    ../ContainerHealthCheckStatusChangeNotification.cpp
    ../ServiceTerminatedNotification.cpp
    ../ServiceTypeState.cpp
    ../ServiceTypeStateManager.cpp
    ../ServiceTypeStatus.cpp
    ../HostingHelpers.cpp
    ../ComDummyReplicator.cpp
    ../SetupConfig.cpp
    ../SetupContainerGroupRequest.cpp
    ../ComGuestServiceInstance.cpp
    ../ComGuestServiceReplica.cpp
    ../ComStatelessGuestServiceTypeFactory.cpp
    ../ComStatefulGuestServiceTypeFactory.cpp
    ../GuestServiceTypeHost.cpp
    ../SingleCodePackageApplicationHost.cpp
    ../InProcessApplicationHost.cpp
    ../SingleCodePackageApplicationHostProxy.cpp
    ../InProcessApplicationHostProxy.cpp
    ../StartRegisterApplicationHostReply.cpp
    ../StartRegisterApplicationHostRequest.cpp
    ../stdafx.cpp
    ../TraceSessionManager.cpp
    ../TokenSecurityAccount.cpp
    ../UnregisterApplicationHostReply.cpp
    ../UnregisterApplicationHostRequest.cpp
    ../UnregisterFabricRuntimeReply.cpp
    ../UnregisterFabricRuntimeRequest.cpp
    ../UpdateCodePackageContextReply.cpp
    ../UpdateCodePackageContextRequest.cpp
    ../UpdateOverlayNetworkRoutesRequest.cpp
    ../UpdateOverlayNetworkRoutesReply.cpp
    ../VersionedApplication.cpp
    ../VersionedServicePackage.cpp
    ../LocalResourceManager.cpp
    ../LocalSecretServiceManager.cpp
    ../HostingHelper.cpp
    ../LocalResourceManager.cpp
    ../ContainerInfoReply.cpp
    ../GetContainerInfoReply.cpp
    ../GetContainerInfoRequest.cpp
    ../GetImagesReply.cpp
    ../NodeAvailableImages.cpp
    )

set( LINUX_SOURCES_CRI
    ../ContainerRuntimeHandler.cpp
    ../cri-api.grpc.pb.cc
    ../cri-api.pb.cc
   )

include_directories("..")

if(BUILD_SF_NATIVE)
    pkg_check_modules(CGROUP REQUIRED IMPORTED_TARGET libcgroup)

    # Fabric and FabricHost share the process activation and IPC implementations.
    list(REMOVE_ITEM LINUX_SOURCES
        ../stdafx.cpp
        ../HttpEndpointSecurityProvider.cpp
        ../ClearContainerHelper.cpp ../ContainerConfig.cpp ../ContainerHostConfig.cpp
        ../ContainerEventConfig.cpp ../ContainerStats.cpp ../RepositoryAuthConfig.cpp
        ../ContainerActivator.cpp ../ContainerActivatorServiceAgent.cpp
        ../ContainerEventTracker.cpp ../ContainerNetworkOperations.cpp
        ../DockerProcessManager.cpp ../DockerUtilities.cpp ../VolumeMapper.cpp
        ../IPAddressProvider.cpp ../IPAMLinux.cpp ../NatIpAddressProvider.cpp
        ../NetworkPluginProcessManager.cpp ../OverlayNetworkPluginOperationsLinux.cpp
        ../OverlayNetworkPlugin.cpp ../OverlayNetworkDriver.cpp ../OverlayNetworkManager.cpp)
    add_library(SfHostingGuest OBJECT)
    target_link_libraries(SfHostingGuest PRIVATE SfComponentModules)
    set_property(TARGET SfHostingGuest PROPERTY CXX_COMPILER_LAUNCHER "")
    target_sources(SfHostingGuest PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/guest.cppm")
    set_property(TARGET SfHostingGuest PROPERTY OPENSF_EAGER_TEMPLATES ON)

    add_library(SfHostingNetwork OBJECT)
    target_link_libraries(SfHostingNetwork PRIVATE SfComponentModules)
    set_property(TARGET SfHostingNetwork PROPERTY CXX_COMPILER_LAUNCHER "")
    target_sources(SfHostingNetwork PUBLIC FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules"
        FILES "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/addresses.cppm"
            "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/nat.cppm")
    set_property(TARGET SfHostingNetwork PROPERTY OPENSF_EAGER_TEMPLATES ON)

    add_library(${lib_Hosting2} STATIC ${LINUX_SOURCES})
    target_sources(${lib_Hosting2} PRIVATE ../ProcessStartup.Linux.cpp)
    set_property(TARGET ${lib_Hosting2} PROPERTY CXX_COMPILER_LAUNCHER "")
    set(hosting_modules
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/activators.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/com.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/events.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/process.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/packages.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/accounts.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/activation.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/config.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/endpoints.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/hosts.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/ipc.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/network.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/principals.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/proxies.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/registration.cppm"
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/subsystem.cppm")
    target_sources(${lib_Hosting2} PRIVATE FILE_SET CXX_MODULES
        BASE_DIRS "${CMAKE_SOURCE_DIR}/opensf/modules" FILES ${hosting_modules})
    # Parse template bodies before exporting them to implementation units.
    set_source_files_properties(${hosting_modules}
        ../InProcessApplicationHostProxy.cpp ../MultiCodePackageApplicationHostProxy.cpp
        PROPERTIES COMPILE_OPTIONS -fno-delayed-template-parsing)
    set_property(TARGET ${lib_Hosting2} PROPERTY CXX_SCAN_FOR_MODULES ON)
    opensf_eager_sources(
        ../ApplicationHostContext.cpp
        ../CleanupContainerCertificateExportRequest.cpp
        ../ConfigureContainerCertificateExportReply.cpp
        ../GetNetworkDeployedPackagesRequest.cpp
        ../ManageOverlayNetworkResourcesReply.cpp
        ../SecurityPrincipalInformation.cpp)
    target_compile_definitions(${lib_Hosting2} PRIVATE SF_PROCESS_ONLY_HOSTING)
    set_source_files_properties(../DownloadManager.cpp ../ProcessActivationManager.cpp
        "${CMAKE_SOURCE_DIR}/opensf/modules/hosting/subsystem.cppm"
        PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_SOURCE_DIR}/opensf/onebox")
    target_link_libraries(${lib_Hosting2} PUBLIC Federation Query ServiceGroup ImageStore
        PRIVATE opensf::os_module opensf::json_module SfComponentModules SfHostingGuest SfHostingNetwork
        PkgConfig::CGROUP ResourceMonitorConfig DnsServiceConfig CentralSecretServiceConfig
        NetworkInventoryManager SystemServices FileStoreService Testability Failover
        TransactionalReplicator LogicalLog KtlLoggerNode)
    set_target_properties(${lib_Hosting2} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})
    return()
endif()

set(Casablanca_LIBRARY ${LIB}cpprest)
set(Casablanca_LIBRARIES ${Casablanca_LIBRARY} ${Boost_LIBRARIES} ${Boost_FRAMEWORK})

add_library(objects_Hosting2 OBJECT ${LINUX_SOURCES})
add_library(objects_Hosting2_CRI OBJECT ${LINUX_SOURCES_CRI})

add_precompiled_header(objects_Hosting2 ../stdafx.h)

add_library(${lib_Hosting2} STATIC $<TARGET_OBJECTS:objects_Hosting2> $<TARGET_OBJECTS:objects_Hosting2_CRI>)

target_link_libraries( ${lib_Hosting2}
    ${Casablanca_LIBRARIES} grpcxx_reflection grpcxx grpc protobuf gpr ares ssl crypto cgroup ${lib_ResourceMonitorConfig}
    )

set_target_properties(${lib_Hosting2} PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_DIR})

