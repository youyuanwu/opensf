// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Federation/ComponentImports.h"
#include "Common/ComponentConfigMacros.h"
#include "Federation/Constants.h"
#include "Federation/FederationConfig.h"

import std;
import opensf.servicemodel.federation;
import opensf.common.strings;
import opensf.common.tracing;

namespace Federation
{
    using namespace Common;

    DEFINE_SINGLETON_COMPONENT_CONFIG(FederationConfig)

    VoteConfig::const_iterator VoteConfig::find(NodeId nodeId, std::wstring const & ringName) const
    {
        for (auto it = begin(); it != end(); ++it)
        {
            if (it->Id == nodeId && it->RingName == ringName)
            {
                return it;
            }
        }

        return end();
    }

    VoteConfig VoteConfig::Parse(StringMap const & entries)
    {
        VoteConfig result;

        // Votes are defined like this:
        // <proxy ID> = <configuration info>...
        //
        StringMap connectionStringsToKeyMap;
        for (auto entry = entries.begin(); entry != entries.end(); ++entry)
        {
            std::wstring const & key = entry->first;
            std::wstring const & value = entry->second;
            std::size_t index = value.find(L',');
            ASSERT_IF(index == std::wstring::npos, "VoteEntry for vote {0} is incorrectly formatted: {1}", key, value);
            std::wstring type = value.substr(0, index);
            std::wstring connectionString = value.substr(index + 1);
            std::wstring ringName;

            NodeId nodeId;
            if (type ==  Constants::SeedNodeVoteType || type == Constants::WindowsAzureVoteType)
            {
                std::wstring idString;
                index = key.find(L'@');
                if (index != std::wstring::npos)
                {
                    ringName = key.substr(index + 1);
                    idString = key.substr(0, index);
                }
                else
                {
                    idString = key;
                }

                ASSERT_IF(!NodeId::TryParse(idString, nodeId), "Could not parse '{0}' into a NodeId", key);
            }
            else if (type == Constants::SqlServerVoteType)
            {
                ErrorCode errorCode = NodeIdGenerator::GenerateFromString(key, nodeId, L"", false, L"");
                ASSERT_IFNOT(errorCode.IsSuccess(), "NodeIdGenerator failed");

                auto existing = connectionStringsToKeyMap.find(connectionString);
                if (existing != connectionStringsToKeyMap.end())
                {
                    Assert::CodingError(
                        "Connection string {0} already associated with key '{1}'",
                        connectionString,
                        existing->second);
                }

                connectionStringsToKeyMap.insert(std::pair<std::wstring, std::wstring>(connectionString, key));
            }
            else
            {
                Assert::CodingError("Unsupported proxy type {0}", type);
            }

            ASSERT_IF(result.find(nodeId, ringName) != result.end(), "Vote configuration for '{0}:{1}' already exists", key, value);
            result.push_back(VoteEntryConfig(nodeId, type, connectionString, ringName));
        }

        return result;
    }
    
    void VoteConfig::WriteTo(TextWriter& w, FormatOptions const&) const
    {
        for (auto it = begin(); it != end(); ++it)
        {
            w.WriteLine("{0}:{1}{2},{3}",
                it->Id,
                it->Type,
                it->RingName.empty() ? L"" : L"," + it->RingName,
                it->ConnectionString);
        }
    }

    bool ParseThresholds(std::vector<double> & thresholds, StringMap const & entries, std::wstring const & name, std::wstring const & defaultThresholds)
    {
        std::wstring data;

        auto it = entries.find(name + L"Threshold");
        if (it != entries.end())
        {
            data = it->second;
        }
        else if (defaultThresholds.size() == 0)
        {
            return false;
        }
        else
        {
            data = defaultThresholds;
        }

        std::vector<std::wstring> values;
        StringUtility::Split<std::wstring>(data, values, L",");

        ASSERT_IF(values.size() > 3, "Too many thresholds configured: {0}", data);
        
        for (std::wstring const & value : values)
        {
            double threshold;
            if (!Config::TryParse<double>(threshold, value))
            {
                Assert::CodingError("Invalid arbitration threshold value: {0}", value);
            }

            ASSERT_IF(thresholds.size() > 0 && thresholds[thresholds.size() - 1] > threshold,
                "Thresholds not in increasing order: {0}", data);

            thresholds.push_back(threshold);
        }

        return true;
    }
}
