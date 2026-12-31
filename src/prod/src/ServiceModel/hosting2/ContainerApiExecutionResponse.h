// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
namespace Hosting2
{
    class ContainerApiExecutionResponse : public Serialization::FabricSerializable
    {
    public:
        ContainerApiExecutionResponse();

        ContainerApiExecutionResponse(
            unsigned short statusCode,
            std::wstring const & contentType,
            std::wstring const & contentEncoding,
            std::vector<std::byte> && responseBody);

        ContainerApiExecutionResponse(ContainerApiExecutionResponse const & other) = default;
        ContainerApiExecutionResponse(ContainerApiExecutionResponse && other) = default;

        ContainerApiExecutionResponse & operator = (ContainerApiExecutionResponse const & other) = default;
        ContainerApiExecutionResponse & operator = (ContainerApiExecutionResponse && other) = default;

        Common::ErrorCode FromPublicApi(FABRIC_CONTAINER_API_EXECUTION_RESPONSE const & apiExecutionResponse);

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_04(StatusCode, ContentType, ContentEncoding, ResponseBody);

    public:
        unsigned short StatusCode;
        std::wstring ContentType;
        std::wstring ContentEncoding;
        std::vector<std::byte> ResponseBody;
    };
}
