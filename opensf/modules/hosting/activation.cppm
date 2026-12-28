module;

#include "ServiceModel/ManifestTypes.h"
#include "ServiceModel/hosting2/HostingTypes.h"
#include "Hosting2/HostingPointers.h"
#include "Hosting2/ActivateContainerRequest.h"
#include "Hosting2/ActivateProcessRequest.h"
#include "Hosting2/HostedServiceParameters.h"
#include "Hosting2/ActivateHostedServiceRequest.h"
#include "Hosting2/CertificateAccessDescription.h"
#include "Hosting2/CodePackageEventNotificationRequest.h"
#include "Hosting2/ConfigureCertificateACLsRequest.h"
#include "Hosting2/ConfigureContainerCertificateExportRequest.h"
#include "Hosting2/EndpointCertificateBinding.h"
#include "Hosting2/ConfigureEndpointBindingAndFirewallPolicyRequest.h"
#include "Hosting2/SecurityPrincipalInformation.h"
#include "Hosting2/ConfigureSecurityPrincipalReply.h"
#include "Hosting2/ConfigureSecurityPrincipalRequest.h"
#include "Hosting2/ContainerApiResult.h"
#include "Hosting2/DeactivateContainerRequest.h"
#include "Hosting2/DownloadContainerImagesRequest.h"
#include "Hosting2/GetContainerInfoReply.h"
#include "Hosting2/GetDeployedNetworksRequest.h"
#include "Hosting2/GetNetworkDeployedPackagesReply.h"
#include "Hosting2/InvokeContainerApiReply.h"
#include "Hosting2/InvokeContainerApiRequest.h"
#include "Hosting2/ManageOverlayNetworkAction.h"
#include "Hosting2/ManageOverlayNetworkResourcesRequest.h"
#include "Hosting2/NodeAvailableImages.h"
#include "Hosting2/SetupContainerGroupRequest.h"
#include "Management/NetworkInventoryManager/common/NIMNetworkAllocationEntry.h"
#include "Hosting2/UpdateOverlayNetworkRoutesRequest.h"

export module opensf.hosting.activation;

template void Common::TextWriter::Write<ServiceModel::SecretsCertificateDescription const &>(
    Common::StringLiteral, ServiceModel::SecretsCertificateDescription const &);

export namespace Common::X509FindType
{
    using ::Common::X509FindType::Enum;
    using ::Common::X509FindType::FindByThumbprint;
}

export namespace Management::NetworkInventoryManager
{
    using ::Management::NetworkInventoryManager::NetworkAllocationEntrySPtr;
}

export namespace Hosting2::ManageOverlayNetworkAction
{
    using ::Hosting2::ManageOverlayNetworkAction::Enum;
}

export namespace ServiceModel
{
    using ::ServiceModel::ContainerCertificateDescription;
    using ::ServiceModel::PrincipalsDescription;
    using ::ServiceModel::SecretsCertificateDescription;
}

export namespace Hosting2
{
    using ::Hosting2::ActivateContainerRequest;
    using ::Hosting2::ActivateHostedServiceRequest;
    using ::Hosting2::ActivateProcessRequest;
    using ::Hosting2::CertificateAccessDescription;
    using ::Hosting2::CodePackageEventNotificationRequest;
    using ::Hosting2::ConfigureContainerCertificateExportRequest;
    using ::Hosting2::ConfigureEndpointBindingAndFirewallPolicyRequest;
    using ::Hosting2::ConfigureResourceACLsRequest;
    using ::Hosting2::ConfigureSecurityPrincipalReply;
    using ::Hosting2::ConfigureSecurityPrincipalRequest;
    using ::Hosting2::ContainerApiResponse;
    using ::Hosting2::ContainerApiResult;
    using ::Hosting2::DeactivateContainerRequest;
    using ::Hosting2::DownloadContainerImagesRequest;
    using ::Hosting2::EndpointCertificateBinding;
    using ::Hosting2::GetContainerInfoReply;
    using ::Hosting2::GetDeployedNetworksRequest;
    using ::Hosting2::GetNetworkDeployedPackagesReply;
    using ::Hosting2::HostedServiceParameters;
    using ::Hosting2::InvokeContainerApiReply;
    using ::Hosting2::InvokeContainerApiRequest;
    using ::Hosting2::ManageOverlayNetworkResourcesRequest;
    using ::Hosting2::NodeAvailableImage;
    using ::Hosting2::SecurityPrincipalInformationSPtr;
    using ::Hosting2::SetupContainerGroupRequest;
    using ::Hosting2::UpdateOverlayNetworkRoutesRequest;
}
