// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------


#pragma once

#include <tuple>

namespace HttpGateway
{
    class ErrorBody : public Common::IFabricJsonSerializable
    {
    public:
        ErrorBody(HttpGateway::ErrorCodeMessageBody errorCodeMessageBody);
        static ErrorBody CreateErrorBodyFromErrorCode(Common::ErrorCode errorCode);
        std::wstring GetErrorCode();
        std::wstring GetErrorMessage();

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Reflect(*this, json_fields);
        }

    private:
        static std::wstring FromErrorCode(Common::ErrorCode errorCode);
        static std::wstring FromErrorMessage(Common::ErrorCode errorCode);
        HttpGateway::ErrorCodeMessageBody errorCodeMessageBody_;

    public:
        static constexpr auto json_fields = std::tuple{
            "Error", &ErrorBody::errorCodeMessageBody_};
    };
}
