// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Naming
{
    class NameDescription
    {
    public:
        NameDescription()
            : name_()
        {
        }

        explicit NameDescription(std::wstring const & name)
            : name_(name)
        {
        }

        ~NameDescription() {};
        
        __declspec(property(get=get_Name)) std::wstring const & Name;
        std::wstring const & get_Name() const { return name_; }

    private:
        std::wstring name_;

    public:
        static constexpr auto json_fields = std::tuple{
            "Name", &NameDescription::name_};
    };
}
