module;

#include "ServiceModel/ManifestTypes.h"
#include "Hosting2/CertificateAccessDescription.h"
#include "Hosting2/ConfigureCertificateACLsRequest.h"
#include "Hosting2/ConfigureContainerCertificateExportRequest.h"
#include "Hosting2/ConfigureSecurityPrincipalRequest.h"

export module opensf.hosting.activation;

template void Common::TextWriter::Write<ServiceModel::SecretsCertificateDescription const &>(
    Common::StringLiteral, ServiceModel::SecretsCertificateDescription const &);

export namespace ServiceModel
{
    using ::ServiceModel::ContainerCertificateDescription;
    using ::ServiceModel::PrincipalsDescription;
    using ::ServiceModel::SecretsCertificateDescription;
}

export namespace Hosting2
{
    using ::Hosting2::CertificateAccessDescription;
    using ::Hosting2::ConfigureContainerCertificateExportRequest;
    using ::Hosting2::ConfigureResourceACLsRequest;
    using ::Hosting2::ConfigureSecurityPrincipalRequest;
}
