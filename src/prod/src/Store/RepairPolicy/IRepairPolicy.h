// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Store
{
    class IRepairPolicy
    {
    public:

        virtual ~IRepairPolicy() { };

        virtual Common::AsyncOperationSPtr BeginGetRepairActionOnOpen(
            RepairDescription const &,
            Common::TimeSpan const &,
            /* [in] */ Common::AsyncCallback const &,
            /* [in] */ Common::AsyncOperationSPtr const &) = 0;

        virtual Common::ErrorCode EndGetRepairActionOnOpen(
            /* [in] */ Common::AsyncOperationSPtr const & operation,
            /* [out] */ RepairAction::Enum &) = 0;
    };

    typedef std::shared_ptr<IRepairPolicy> IRepairPolicySPtr;
}
