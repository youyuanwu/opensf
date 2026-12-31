// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.common.json;
import opensf.hosting.activation;

using namespace Common;
using namespace Hosting2;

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
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<ContainerApiResult&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}

ContainerApiResponse::ContainerApiResponse(unsigned status, std::wstring && contentType, std::wstring && contentEncoding, std::wstring && body)
    : result_(status, std::move(contentType), std::move(contentEncoding), std::move(body))
{
}

std::wstring ContainerApiResponse::ToString() const
{
    std::wstring objectString;
    auto error = opensf::serialize_json(const_cast<ContainerApiResponse&>(*this), objectString);
    if (!error.IsSuccess())
    {
        return std::wstring();
    }

    return objectString;
}
