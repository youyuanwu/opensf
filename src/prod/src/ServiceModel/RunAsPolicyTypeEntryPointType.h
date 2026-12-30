// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include <string>

namespace Common
{
    class ErrorCode;
    class TextWriter;
}

namespace ServiceModel
{
    namespace RunAsPolicyTypeEntryPointType
    {
        enum Enum
        {
            Setup = 0,
            Main = 1,
            All = 2,
        };

        void WriteToTextWriter(Common::TextWriter & w, Enum const & val);
        Common::ErrorCode FromString(std::wstring const & value, /* [out] */ Enum & val);
		std::wstring EnumToString(ServiceModel::RunAsPolicyTypeEntryPointType::Enum val);
    };
}
