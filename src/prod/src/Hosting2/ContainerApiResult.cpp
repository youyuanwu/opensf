// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/JsonUInt32.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.hosting.activation;
import opensf.json;

using namespace Common;
using namespace Hosting2;

namespace Hosting2::ContainerApiJson
{
    template<class StatusType, class Text>
    struct ResultFields
    {
        StatusType Status;
        Text ContentType;
        Text ContentEncoding;
        Text Body;

        static constexpr std::string_view json_key(std::string_view name)
        {
            if (name == "ContentType") { return "Content-Type"; }
            if (name == "ContentEncoding") { return "Content-Encoding"; }
            return name;
        }
    };

    template<class T>
    struct ResponseFields
    {
        T ContainerApiResult;
    };

    using OutputText = std::optional<std::variant<std::wstring const *, std::wstring>>;
    using Output = ResultFields<unsigned, OutputText>;
    using Input = ResultFields<JsonUInt32Input, std::optional<std::wstring>>;

    static OutputText ForOutput(std::wstring const & text)
    {
        if (text.empty()) { return std::nullopt; }
        // Borrow normal payloads, copying only when SF's null terminator cuts a string short.
        auto end = text.find(L'\0');
        if (end != std::wstring::npos) { return text.substr(0, end); }
        return &text;
    }

    static Output ForOutput(ContainerApiResult const & result)
    {
        if (result.Body().empty()) { return {result.Status(), {}, {}, {}}; }
        return {result.Status(), ForOutput(result.ContentType()), ForOutput(result.ContentEncoding()), ForOutput(result.Body())};
    }
}

using namespace Hosting2::ContainerApiJson;

ContainerApiResult::ContainerApiResult(unsigned status, std::wstring && contentType, std::wstring && contentEncoding, std::wstring && body)
    : status_(status)
    , contentType_(std::move(contentType))
    , contentEncoding_(std::move(contentEncoding))
    , body_(std::move(body))
{
}

void ContainerApiResult::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
{
    w.Write(ToString());
}

std::wstring ContainerApiResult::ToString() const
{
    return opensf::json::write_legacy_utf16(ForOutput(*this)).value_or(L"");
}

ContainerApiResponse::ContainerApiResponse(unsigned status, std::wstring && contentType, std::wstring && contentEncoding, std::wstring && body)
    : result_(status, std::move(contentType), std::move(contentEncoding), std::move(body))
{
}

std::wstring ContainerApiResponse::ToString() const
{
    std::wstring output;
    if (!ToJsonString(output).IsSuccess()) { return {}; }
    return output;
}

ErrorCode ContainerApiResponse::ToJsonString(std::wstring & output) const
{
    auto text = opensf::json::write_legacy_utf16(ResponseFields{ForOutput(result_)});
    if (!text) { return ErrorCodeValue::SerializationError; }
    output = std::move(*text);
    return ErrorCode::Success();
}

ErrorCode ContainerApiResponse::FromJsonString(std::wstring_view input)
{
    auto parsed = opensf::json::read_wire<ResponseFields<Input>>(input);
    if (!parsed) { return ErrorCodeValue::SerializationError; }
    auto & fields = parsed->ContainerApiResult;
    auto status = result_.Status();
    if (!TryReadJsonUInt32(fields.Status, status)) { return ErrorCodeValue::SerializationError; }
    result_ = ContainerApiResult(status,
        std::move(fields.ContentType).value_or(result_.ContentType()),
        std::move(fields.ContentEncoding).value_or(result_.ContentEncoding()),
        std::move(fields.Body).value_or(result_.Body()));
    return ErrorCode::Success();
}
