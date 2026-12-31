// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Client
{
    class PropertyBatchResult
        : public Api::IPropertyBatchResult
        , public Common::ComponentRoot
    {
    public: 
        PropertyBatchResult(Naming::NamePropertyOperationBatchResult &&);
        virtual ~PropertyBatchResult() {};

        std::uint32_t GetFailedOperationIndexInRequest();

        Common::ErrorCode GetError();

        Common::ErrorCode GetProperty(
            /* [in] */ std::uint32_t operationIndexInRequest,
            /* [out] */ Naming::NamePropertyResult &);

    private:
        std::map<std::uint32_t, Naming::NamePropertyResult> properties_;
        std::vector<std::uint32_t> propertiesNotFound_;
        std::uint32_t failedOperationIndex_;
        Common::ErrorCode error_;
    };
}
