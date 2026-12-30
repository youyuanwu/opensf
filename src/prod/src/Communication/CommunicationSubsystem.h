// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <string>
#include "Common/FabricSerialization.h"
#include "Common/Types.h"
#include "Common/macro.h"
#include "Common/ITextWritable.h"
#include "Common/TimeSpan.h"
#include "Common/RwLock.h"
#include "Common/AsyncOperationFwd.h"

namespace Common { class ErrorCode; }

#include "Common/FabricComponentState.h"
#include "Common/AsyncFabricComponent.h"

namespace Common
{
    class ComponentRoot;
    class FabricNodeConfig;
}

namespace Hosting2
{
    class IHostingSubsystem;
    class IRuntimeSharingHelper;
}

namespace Naming { class NamingService; }
namespace Reliability { class IReliabilitySubsystem; }
namespace Transport
{
    class IpcServer;
    class SecuritySettings;
}

namespace Communication
{
    class CommunicationSubsystem;
    typedef std::unique_ptr<CommunicationSubsystem> CommunicationSubsystemUPtr;

    class CommunicationSubsystem : public Common::AsyncFabricComponent
    {
    public:
        CommunicationSubsystem(
            /* [in] */ Reliability::IReliabilitySubsystem &,
            /* [in] */ Hosting2::IHostingSubsystem &,
            /* [in] */ Hosting2::IRuntimeSharingHelper &,
            /* [in] */ Transport::IpcServer &,
            std::wstring const & listenAddress,
            std::wstring const & replicatorAddress,
            Transport::SecuritySettings const& clusterSecuritySettings,
            std::wstring const & workingDir,
            std::shared_ptr<Common::FabricNodeConfig> const& nodeConfig,
            Common::ComponentRoot const &);

        ~CommunicationSubsystem();

        __declspec (property(get=get_NamingService)) Naming::NamingService & NamingService;
        Naming::NamingService & get_NamingService() const;

        void EnableServiceRoutingAgent();

        Common::ErrorCode SetClusterSecurity(Transport::SecuritySettings const & securitySettings);
        Common::ErrorCode SetNamingGatewaySecurity(Transport::SecuritySettings const & securitySettings);

        Common::AsyncOperationSPtr BeginCreateNamingService(Common::TimeSpan, Common::AsyncCallback const &, Common::AsyncOperationSPtr const &);
        Common::ErrorCode EndCreateNamingService(Common::AsyncOperationSPtr const &);

    protected:
        Common::AsyncOperationSPtr OnBeginOpen(
            Common::TimeSpan timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) override;
        Common::ErrorCode OnEndOpen(Common::AsyncOperationSPtr const &) override;

        Common::AsyncOperationSPtr OnBeginClose(
            Common::TimeSpan timeout,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) override;
        Common::ErrorCode OnEndClose(Common::AsyncOperationSPtr const &) override;

        void OnAbort() override;

    private:
        class Impl;
        std::unique_ptr<CommunicationSubsystem::Impl> implUPtr_;
    };
}
