// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/StringUtility.h"
#include "ServiceModel/NetworkTypeNames.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.fabrictypes.internal;
import opensf.servicemodel.manifest;

using namespace Common;
using namespace ServiceModel;

void NetworkType::WriteToTextWriter(TextWriter & w, Enum const & val)
{
    std::wstring result = EnumToString(val);
    w << result;
}

std::wstring NetworkType::EnumToString(ServiceModel::NetworkType::Enum val)
{
    std::wstring result;
    if ((val & NetworkType::Open) == NetworkType::Open)
    {
        if (result.empty())
        {
            result = NetworkType::OpenStr;
        }
        else
        {
            result = wformatString("{0}{1}{2}", result, NetworkType::NetworkSeparator, NetworkType::OpenStr);
        }
    }

    if ((val & NetworkType::Other) == NetworkType::Other)
    {
        if (result.empty())
        {
            result = NetworkType::OtherStr;
        }
        else
        {
            result = wformatString("{0}{1}{2}", result, NetworkType::NetworkSeparator, NetworkType::OtherStr);
        }
    }
        
    if ((val & NetworkType::Isolated) == NetworkType::Isolated)
    {
        if (result.empty())
        {
            result = NetworkType::IsolatedStr;
        }
        else
        {
            result = wformatString("{0}{1}{2}", result, NetworkType::NetworkSeparator, NetworkType::IsolatedStr);
        }
    }

    return result;
}

ErrorCode NetworkType::FromString(std::wstring const & value, /* [out] */ Enum & val)
{
    std::vector<std::wstring> enumValues;
    StringUtility::Split<std::wstring>(value, enumValues, NetworkType::NetworkSeparator, true);
    bool updated = false;

    for (int i = 0; i < enumValues.size(); i++)
    {
        if (enumValues[i] == NetworkType::OpenStr || enumValues[i] == L"default")
        {
            val = val | NetworkType::Open;
            updated = true;
        }

        if (enumValues[i] == NetworkType::OtherStr)
        {
            val = val | NetworkType::Other;
            updated = true;
        }

        if (enumValues[i] == NetworkType::IsolatedStr)
        {
            val = val | NetworkType::Isolated;
            updated = true;
        }
    }

    if (updated)
    {
        return ErrorCode(ErrorCodeValue::Success);
    }
    else
    {
        return ErrorCode::FromHResult(Common::HResultValues::InvalidArgument);
    }
}

FABRIC_CONTAINER_NETWORK_TYPE NetworkType::ToPublicApi(Enum networkType)
{
    FABRIC_CONTAINER_NETWORK_TYPE containerNetworkType = FABRIC_CONTAINER_NETWORK_TYPE_OTHER;

    if ((networkType & NetworkType::Open) == NetworkType::Open)
    {
        containerNetworkType = (FABRIC_CONTAINER_NETWORK_TYPE)(containerNetworkType | FABRIC_CONTAINER_NETWORK_TYPE_OPEN);
    }

    if ((networkType & NetworkType::Isolated) == NetworkType::Isolated)
    {
        containerNetworkType = (FABRIC_CONTAINER_NETWORK_TYPE)(containerNetworkType | FABRIC_CONTAINER_NETWORK_TYPE_ISOLATED);
    }
    
    return containerNetworkType;
}

bool NetworkType::IsMultiNetwork(std::wstring const & networkingMode)
{
    return StringUtility::ContainsCaseInsensitive(networkingMode, NetworkType::NetworkSeparator);
}