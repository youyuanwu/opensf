// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/EnumTrace.h"
#include "Common/FabricSerialization.h"
#include "Common/Global.h"
#include "Common/FormatHandler.h"
#include "Reliability/Failover/ra/ProxyActionsListTypes.h"
#include "Reliability/Failover/ra/ProxyActions.h"
#include "Reliability/Failover/ra/ProxyActionsList.h"

namespace Reliability::ReconfigurationAgentComponent
{
    class ProxyActionsList::ConcurrentExecutionCompatibilityLookupTable {
        DENY_COPY(ConcurrentExecutionCompatibilityLookupTable);

    public:
        ConcurrentExecutionCompatibilityLookupTable();

        bool CanExecuteConcurrently(ProxyActionsListTypes::Enum const runningAction, ProxyActionsListTypes::Enum const actionToRun) const;

    private:
        bool lookupTable_[ProxyActionsListTypes::ProxyActionsListTypesCount][ProxyActionsListTypes::ProxyActionsListTypesCount];

        void MakeCompatibleWithEverythingExceptLifecycleAndSelf(ProxyActionsListTypes::Enum action);
    };
}

export module opensf.failover.ra.actions;

export namespace Reliability::ReconfigurationAgentComponent
{
    using ::Reliability::ReconfigurationAgentComponent::ActionListInfo;
    using ::Reliability::ReconfigurationAgentComponent::ProxyActionsList;
}
