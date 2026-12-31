module;

#include "Hosting2/DeploymentTypes.h"
#include "Hosting2/EndpointProviderTypes.h"
#include "Hosting2/PortAclRef.h"
#include "Hosting2/portcertref.h"
#include "Hosting2/PortAclMap.h"
#include "Hosting2/ServicePackageEnvironmentContext.h"

export module opensf.hosting.endpoints;
import std;

export namespace Common
{
    using ::Common::FabricComponent;
    using ::Common::FabricComponentState;
    namespace X509FindType { using ::Common::X509FindType::Enum; }
}

export namespace ServiceModel
{
    using ::ServiceModel::EndpointBindingPolicyDescription;
    using ::ServiceModel::EndpointDescription;
    namespace GrantAccessType
    {
        using ::ServiceModel::GrantAccessType::Enum;
        using ::ServiceModel::GrantAccessType::WriteToTextWriter;
    }
    namespace NetworkType
    {
        using ::ServiceModel::NetworkType::Enum;
        using ::ServiceModel::NetworkType::operator|;
    }
    namespace ProtocolType
    {
        using ::ServiceModel::ProtocolType::Http;
        using ::ServiceModel::ProtocolType::Https;
    }
}

export namespace Hosting2
{
    using ::Hosting2::EndpointProvider;
    using ::Hosting2::EndpointResource;
    using ::Hosting2::EndpointResourceSPtr;
    using ::Hosting2::EnvironmentResource;
    using ::Hosting2::HttpPortAclCallback;
    using ::Hosting2::PortAclMap;
    using ::Hosting2::PortAclRef;
    using ::Hosting2::PortAclRefSPtr;
    using ::Hosting2::PortCertRef;
    using ::Hosting2::PortCertRefSPtr;
    using ::Hosting2::PortCertificateBindingCallback;
    using ::Hosting2::SecurityPrincipalInformationSPtr;
    using ::Hosting2::ServicePackageInstanceEnvironmentContext;
    using ::Hosting2::ServicePackageInstanceIdentifier;

    class GuestEndpoints : public Common::IFabricJsonSerializable
    {
    public:
        void Insert(std::wstring const & name, std::wstring const & address)
        {
            endpoints_.emplace(name, address);
        }

        BEGIN_JSON_SERIALIZABLE_PROPERTIES()
            SERIALIZABLE_PROPERTY_SIMPLE_MAP(GuestEndpoints::EndpointsParameter, endpoints_)
        END_JSON_SERIALIZABLE_PROPERTIES()

    private:
        std::map<std::wstring, std::wstring> endpoints_;
        inline static Common::WStringLiteral const EndpointsParameter{L"Endpoints"};
    };
}
