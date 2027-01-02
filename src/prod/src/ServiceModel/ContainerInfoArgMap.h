// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <map>
#include <string>

namespace Common { class ErrorCode; }

namespace ServiceModel
{
    class ContainerInfoArgMap
    {
    public:
        void Insert(std::wstring const & key, std::wstring const & value);

        std::wstring GetValue(std::wstring const & key);

        bool ContainsKey(std::wstring const & key);

        void Erase(std::wstring const & key);

        Common::ErrorCode ToJsonString(std::wstring & json) const;
        Common::ErrorCode FromJsonString(std::wstring const & json);

    private:
        std::map<std::wstring, std::wstring> containerInfoArgMap_;
    };
}
