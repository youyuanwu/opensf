// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include "Common/RwLock.h"
#include "Common/TextTraceComponent.h"
#include "Common/ComponentRoot.h"
#include "Common/Threadpool.h"
#include "Common/EventArgs.h"
#include "Common/Event.h"
#include "Common/FabricComponentState.h"
#include "Common/AsyncFabricComponent.h"
#include "Common/SystemHealthReportCode.h"

namespace Client { class HealthReportingComponent; }
namespace Common { class FabricNodeConfig; }
namespace HttpGateway { class HttpGatewayImpl; }
namespace Naming
{
    class EntreeServiceProxy;
    class ProxyToEntreeServiceIpcChannel;
}
namespace Transport { class SecuritySettings; class TransportSecurity; }

namespace FabricGateway
{
    class Gateway;
    typedef std::shared_ptr<Gateway> GatewaySPtr;

    class Gateway
        : public Common::ComponentRoot
        , public Common::AsyncFabricComponent
        , public Common::TextTraceComponent<Common::TraceTaskCodes::FabricGateway>
    {
    public:
        ~Gateway() override;

        static Common::ErrorCode Create(
            std::shared_ptr<Common::FabricNodeConfig> const &,
            std::wstring const &,
            /* [out] */ GatewaySPtr &fabricGatewaySPtr);

        static Common::AsyncOperationSPtr BeginCreateAndOpen(
            std::wstring const &,
            std::shared_ptr<Common::FabricNodeConfig> &&,
            /* [in] */ Common::AsyncCallback const & callback);

        typedef Common::EventT<Common::ErrorCode> FailedEvent;
        static Common::AsyncOperationSPtr BeginCreateAndOpen(
            std::wstring const &,
            FailedEvent::EventHandler const & failedEventHandler,
            /* [in] */ Common::AsyncCallback const & callback);

        static Common::ErrorCode EndCreateAndOpen(
            /* [in] */ Common::AsyncOperationSPtr const & operation,
            /* [out] */ GatewaySPtr & server);

        FailedEvent::HHandler RegisterFailedEvent(FailedEvent::EventHandler const & handler);
        bool UnRegisterFailedEvent(FailedEvent::HHandler hHandler);
        std::shared_ptr<Transport::TransportSecurity const> Test_GetClientSecurity() const;

    protected:

        //
        // AsyncFabricComponent methods.
        //

        Common::AsyncOperationSPtr OnBeginOpen(
            /* [in] */ Common::TimeSpan timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) override;

        Common::ErrorCode OnEndOpen(/* [in] */ Common::AsyncOperationSPtr const & asyncOperation) override;

        Common::AsyncOperationSPtr OnBeginClose(
            /* [in] */ Common::TimeSpan timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) override;

        Common::ErrorCode OnEndClose(/* [in] */ Common::AsyncOperationSPtr const & asyncOperation) override;

        void OnAbort() override;

    private:
        Gateway(std::shared_ptr<Common::FabricNodeConfig> const &config);

        class CreateAndOpenAsyncOperation;
        class OpenAsyncOperation;
        class CloseAsyncOperation;

        Common::ErrorCode CreateSecuritySettings(/* [out] */ Transport::SecuritySettings &);
        void EnableTransportHealthReporting();
        void ReportTransportHealth(
            Common::SystemHealthReportCode::Enum reportCode,
            std::wstring const & dynamicProperty,
            std::wstring const & property,
            Common::TimeSpan ttl);

        void RegisterForConfigUpdates();
        void SecuritySettingUpdateHandler(std::weak_ptr<Common::ComponentRoot> const &);
        Common::ErrorCode OnSecuritySettingsUpdated();

        void RecordError(Common::ErrorCode const & error);
        Common::ErrorCode GetError();

        void ReportCrlHealth(size_t cacheSize, std::wstring const & description); 

        std::unique_ptr<Naming::EntreeServiceProxy> entreeServiceProxy_;
        std::unique_ptr<Naming::ProxyToEntreeServiceIpcChannel> proxyIpcClient_;
        std::shared_ptr<HttpGateway::HttpGatewayImpl> httpGateway_;
        std::shared_ptr<Common::FabricNodeConfig> config_;

        std::shared_ptr<Client::HealthReportingComponent> healthClient_;
        Common::RwLock securitySettingsUpdateLock_;

        FailedEvent failedEvent_;
        Common::ErrorCode error_;
        Common::RwLock errorLock_;
    };
}

