module;

#include "Common/ActivityDescription.h"
#include "Common/ErrorCode.h"
#include "Common/FabricSerialization.h"
#include "Common/TextWriter.h"
#include "Common/VariableArgument.h"
#include "Common/TimeSpan.h"
#include "Hosting2/ActivateCodePackageReply.h"
#include "Hosting2/ActivateContainerReply.h"
#include "Hosting2/ActivateProcessReply.h"
#include "Hosting2/ApplicationHostCodePackageOperationReply.h"
#include "Hosting2/AssignIpAddressesReply.h"
#include "Hosting2/AssignIpAddressesRequest.h"
#include "Hosting2/CleanupApplicationPrincipalsReply.h"
#include "Hosting2/CleanupSecurityPrincipalRequest.h"
#include "Hosting2/CodePackageEventNotificationReply.h"
#include "Hosting2/ConfigureCrashDumpReply.h"
#include "Hosting2/ConfigureCrashDumpRequest.h"
#include "Hosting2/ConfigureEndpointSecurityRequest.h"
#include "Hosting2/ConfigureNodeForDnsServiceRequest.h"
#include "Hosting2/ConfigureSMBShareRequest.h"
#include "Hosting2/ConfigureSharedFolderACLRequest.h"
#include "Hosting2/ContainerHealthCheckStatusChangeNotification.h"
#include "Hosting2/ContainerInfoReply.h"
#include "Hosting2/ContainerOperationReply.h"
#include "Hosting2/CreateSymbolicLinkRequest.h"
#include "Hosting2/DeactivateCodePackageReply.h"
#include "Hosting2/DeactivateHostedServiceRequest.h"
#include "Hosting2/DeactivateProcessReply.h"
#include "Hosting2/DeactivateProcessRequest.h"
#include "Hosting2/DeleteApplicationFoldersReply.h"
#include "Hosting2/DeleteContainerImagesRequest.h"
#include "Hosting2/DeleteFolderRequest.h"
#include "Hosting2/DisableNodeRequest.h"
#include "Hosting2/DockerProcessTerminatedNotification.h"
#include "Hosting2/EnableNodeRequest.h"
#include "Hosting2/FabricHostOperationReply.h"
#include "Hosting2/FabricUpgradeRequest.h"
#include "Hosting2/FinishRegisterApplicationHostReply.h"
#include "Hosting2/FinishRegisterApplicationHostRequest.h"
#include "Hosting2/GetContainerInfoRequest.h"
#include "Hosting2/GetDeployedNetworksReply.h"
#include "Hosting2/GetFabricProcessSidReply.h"
#include "Hosting2/GetImagesReply.h"
#include "Hosting2/InvalidLeaseReplyBody.h"
#include "Hosting2/NodeDisabledNotification.h"
#include "Hosting2/NodeEnabledNotification.h"
#include "Hosting2/RegisterContainerActivatorServiceReply.h"
#include "Hosting2/RegisterContainerActivatorServiceRequest.h"
#include "Hosting2/RegisterFabricActivatorClientReply.h"
#include "Hosting2/RegisterFabricActivatorClientRequest.h"
#include "Hosting2/RegisterFabricRuntimeReply.h"
#include "Hosting2/RegisterServiceTypeReply.h"
#include "Hosting2/ServiceTerminatedNotification.h"
#include "Hosting2/UnregisterApplicationHostReply.h"
#include "Hosting2/UnregisterApplicationHostRequest.h"
#include "Hosting2/UnregisterFabricRuntimeReply.h"
#include "Hosting2/UnregisterFabricRuntimeRequest.h"
#include "Hosting2/UpdateCodePackageContextReply.h"
#include "Hosting2/UpdateOverlayNetworkRoutesReply.h"

export module opensf.hosting.ipc;

// Parse the delayed variadic writer with the IPC argument conversions visible.
template void Common::TextWriter::Write<Common::ErrorCode const &>(
    Common::StringLiteral, Common::ErrorCode const &);
template Common::literal_holder<char>::literal_holder(char const (&)[2]);

export using ::ArrayPair;

export namespace Common
{
    using ::Common::ActivityDescription;
}

export namespace Hosting2
{
    using ::Hosting2::ActivateCodePackageReply;
    using ::Hosting2::ActivateContainerReply;
    using ::Hosting2::ActivateProcessReply;
    using ::Hosting2::ApplicationHostCodePackageOperationReply;
    using ::Hosting2::AssignIpAddressesReply;
    using ::Hosting2::AssignIpAddressesRequest;
    using ::Hosting2::CleanupApplicationPrincipalsReply;
    using ::Hosting2::CleanupSecurityPrincipalRequest;
    using ::Hosting2::CodePackageEventNotificationReply;
    using ::Hosting2::ConfigureCrashDumpReply;
    using ::Hosting2::ConfigureCrashDumpRequest;
    using ::Hosting2::ConfigureEndpointSecurityRequest;
    using ::Hosting2::ConfigureNodeForDnsServiceRequest;
    using ::Hosting2::ConfigureSMBShareRequest;
    using ::Hosting2::ConfigreSharedFolderACLRequest;
    using ::Hosting2::ContainerHealthStatusInfo;
    using ::Hosting2::ContainerHealthCheckStatusChangeNotification;
    using ::Hosting2::ContainerInfoReply;
    using ::Hosting2::ContainerOperationReply;
    using ::Hosting2::CreateSymbolicLinkRequest;
    using ::Hosting2::DeactivateCodePackageReply;
    using ::Hosting2::DeactivateHostedServiceRequest;
    using ::Hosting2::DeactivateProcessReply;
    using ::Hosting2::DeactivateProcessRequest;
    using ::Hosting2::DeleteApplicationFoldersReply;
    using ::Hosting2::DeleteContainerImagesRequest;
    using ::Hosting2::DeleteFolderRequest;
    using ::Hosting2::DisableNodeRequest;
    using ::Hosting2::DockerProcessTerminatedNotification;
    using ::Hosting2::EnableNodeRequest;
    using ::Hosting2::FabricHostOperationReply;
    using ::Hosting2::FabricUpgradeRequest;
    using ::Hosting2::FinishRegisterApplicationHostReply;
    using ::Hosting2::FinishRegisterApplicationHostRequest;
    using ::Hosting2::GetContainerInfoRequest;
    using ::Hosting2::GetDeployedNetworksReply;
    using ::Hosting2::GetFabricProcessSidReply;
    using ::Hosting2::GetImagesReply;
    using ::Hosting2::InvalidateLeaseReplyBody;
    using ::Hosting2::NodeDisabledNotification;
    using ::Hosting2::NodeEnabledNotification;
    using ::Hosting2::RegisterContainerActivatorServiceReply;
    using ::Hosting2::RegisterContainerActivatorServiceRequest;
    using ::Hosting2::RegisterFabricActivatorClientReply;
    using ::Hosting2::RegisterFabricActivatorClientRequest;
    using ::Hosting2::RegisterFabricRuntimeReply;
    using ::Hosting2::RegisterServiceTypeReply;
    using ::Hosting2::ServiceTerminatedNotification;
    using ::Hosting2::UnregisterApplicationHostReply;
    using ::Hosting2::UnregisterApplicationHostRequest;
    using ::Hosting2::UnregisterFabricRuntimeReply;
    using ::Hosting2::UnregisterFabricRuntimeRequest;
    using ::Hosting2::UpdateCodePackageContextReply;
    using ::Hosting2::UpdateOverlayNetworkRoutesReply;
}
