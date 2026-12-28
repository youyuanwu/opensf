module;

#include "../common/AsyncCallback.h"
#include "Common/JsonReaderHelper.h"
#include "Common/Threadpool.h"
#include "Common/ComProxyXmlLiteReader.h"
#include "Hosting2/FlatIPConfiguration.h"
#include "Hosting2/OverlayIPAMTypes.h"
#include "Hosting2/OverlayNetworkDefinition.h"
#include "Hosting2/OverlayNetworkContainerParameters.h"
#include "Hosting2/OverlayNetworkResourceProvider.h"
#include "Hosting2/OverlayNetworkRoute.h"
#include "Hosting2/OverlayNetworkRoutingInformation.h"

export module opensf.hosting.network;

// The retry operations instantiate enable_shared_from_this with delayed parsing.
template std::weak_ptr<Common::AsyncOperation> & std::weak_ptr<Common::AsyncOperation>::operator=(
    Common::AsyncOperationSPtr const &) noexcept;

// Keep the XML visitor callbacks visible to Clang's delayed parser.
template bool std::function<bool(std::wstring const &, std::wstring const &)>::operator()(
    std::wstring const &, std::wstring const &) const;
template bool std::function<bool(Common::ComProxyXmlLiteReaderUPtr &, std::wstring const &)>::operator()(
    Common::ComProxyXmlLiteReaderUPtr &, std::wstring const &) const;

// Instantiate the pool and reservation operations with their container definitions.
using NetworkResources = std::unordered_set<Hosting2::OverlayNetworkResourceSPtr>;
using ReservedPackages = std::map<std::wstring, std::vector<std::wstring>>;
template std::unordered_set<std::wstring>::~unordered_set();
template std::list<std::wstring>::list(std::list<std::wstring> &&) noexcept;
template std::pair<NetworkResources::iterator, bool> NetworkResources::insert(
    Hosting2::OverlayNetworkResourceSPtr const &);
template ReservedPackages::iterator ReservedPackages::erase(ReservedPackages::iterator);
template ReservedPackages::map(ReservedPackages &&) noexcept;
template void Common::TextLevelTraceWriter::operator()(
    Common::LogLevel::Enum, Common::StringLiteral, std::wstring const &, Common::StringLiteral const &,
    std::wstring const &, Common::ErrorCode const &) const;

export namespace Common
{
    using ::Common::ComProxyXmlLiteReader;
    using ::Common::ComProxyXmlLiteReaderUPtr;
    using ::Common::FabricComponentState;
    using ::Common::Threadpool;
    using ::Common::Timer;
    using ::Common::TimerSPtr;
}

export namespace Hosting2
{
    using ::Hosting2::FlatIPConfiguration;
    using ::Hosting2::GhostChangeCallback;
    using ::Hosting2::HostingConfig;
    using ::Hosting2::IOverlayIPAMSPtr;
    using ::Hosting2::InternalReplenishNetworkResourcesCallback;
    using ::Hosting2::OverlayIPAM;
    using ::Hosting2::OverlayNetworkContainerParameters;
    using ::Hosting2::OverlayNetworkDefinition;
    using ::Hosting2::OverlayNetworkDefinitionSPtr;
    using ::Hosting2::OverlayNetworkResource;
    using ::Hosting2::OverlayNetworkResourceProvider;
    using ::Hosting2::OverlayNetworkResourceSPtr;
    using ::Hosting2::OverlayNetworkRoute;
    using ::Hosting2::OverlayNetworkRouteSPtr;
    using ::Hosting2::OverlayNetworkRoutingInformation;
}
