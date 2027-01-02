#pragma once

#include <map>
#include <string>

namespace Common { class ErrorCode; }

namespace ServiceModel
{
    struct ServiceEndpoints
    {
        std::map<std::wstring, std::wstring> Endpoints;

        Common::ErrorCode ToJsonString(std::wstring & output) const;
        Common::ErrorCode FromJsonString(std::wstring const & input);
    };
}
