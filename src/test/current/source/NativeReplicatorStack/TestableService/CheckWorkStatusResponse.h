// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TestableService
{
    class CheckWorkStatusReponse : public Common::IFabricJsonSerializable
    {
    public:
        PROPERTY(WorkStatusEnum::Enum, workStatus_, WorkStatus)
        PROPERTY(NTSTATUS, statusCode_, StatusCode)

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Enum(L"WorkStatus", workStatus_);
            fields.Field(L"StatusCode", statusCode_);
        }

    private:
        NTSTATUS statusCode_;
        WorkStatusEnum::Enum workStatus_;
    };
}
