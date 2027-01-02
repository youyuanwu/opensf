// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <string>
#include <string_view>

namespace Common
{
    class ErrorCode;
    class FormatOptions;
    class TextWriter;
}

namespace Hosting2
{
    class ContainerApiResult
    {
    public:
        ContainerApiResult(
            unsigned status,
            std::wstring && contentType,
            std::wstring && contentEncoding,
            std::wstring && body);

        ContainerApiResult() = default;

        unsigned Status() const { return status_; }
        std::wstring const & ContentType() const { return contentType_; }
        std::wstring const & ContentEncoding() const { return contentEncoding_; }
        std::wstring const & Body() const { return body_; }

        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

    private:
        unsigned status_{};
        std::wstring contentType_;
        std::wstring contentEncoding_;
        std::wstring body_;
    };

    class ContainerApiResponse
    {
    public:
        ContainerApiResponse(
            unsigned status,
            std::wstring && contentType,
            std::wstring && contentEncoding,
            std::wstring && body);

        ContainerApiResponse() = default;

        ContainerApiResult const & Result() const { return result_; }

        std::wstring ToString() const;
        Common::ErrorCode ToJsonString(std::wstring & output) const;
        Common::ErrorCode FromJsonString(std::wstring_view input);

    private:
        ContainerApiResult result_;
    };
}
