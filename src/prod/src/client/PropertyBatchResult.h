// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Client
{
    class PropertyBatchResult
        : public Api::IPropertyBatchResult
        , public Common::ComponentRoot
    {
    public: 
        PropertyBatchResult(Naming::NamePropertyOperationBatchResult &&);
        virtual ~PropertyBatchResult() {};

        Common::Win32ULong GetFailedOperationIndexInRequest();

        Common::ErrorCode GetError();

        Common::ErrorCode GetProperty(
            /* [in] */ Common::Win32ULong operationIndexInRequest,
            /* [out] */ Naming::NamePropertyResult &);

    private:
        std::map<Common::Win32ULong, Naming::NamePropertyResult> properties_;
        std::vector<Common::Win32ULong> propertiesNotFound_;
        Common::Win32ULong failedOperationIndex_;
        Common::ErrorCode error_;
    };
}
