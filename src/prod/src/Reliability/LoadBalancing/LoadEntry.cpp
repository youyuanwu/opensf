// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/AssertWF.h"

import std;
import opensf.common.formatting;
import opensf.loadbalancing.metrics;

using namespace Common;
using namespace Reliability::LoadBalancingComponent;

LoadEntry::LoadEntry()
    : values_()
{
}

LoadEntry::LoadEntry(std::size_t metricCount, std::int64_t value)
{
    values_.resize(metricCount, value);
}

LoadEntry::LoadEntry(std::vector<std::int64_t> && values)
    : values_(std::move(values))
{
}

LoadEntry::LoadEntry(LoadEntry const& other)
    : values_(other.values_)
{
}

LoadEntry::LoadEntry(LoadEntry && other)
    : values_(std::move(other.values_))
{
}

LoadEntry & LoadEntry::operator = (LoadEntry && other)
{
    if (this != &other)
    {
        values_ = std::move(other.values_);
    }

    return *this;
}

LoadEntry & LoadEntry::operator +=(LoadEntry const & other)
{
    ASSERT_IFNOT(values_.size() == other.values_.size(), "Cannot add a LoadEntry with different size");

    for (std::size_t i = 0; i < values_.size(); i++)
    {
        AddLoadValue(values_[i], other.values_[i], i);
    }

    return *this;
}

LoadEntry & LoadEntry::operator -=(LoadEntry const & other)
{
    ASSERT_IFNOT(values_.size() == other.values_.size(), "Cannot subtract a LoadEntry with different size");

    for (std::size_t i = 0; i < values_.size(); i++)
    {
        AddLoadValue(values_[i], -other.values_[i], i);
    }

    return *this;
}

bool LoadEntry::operator >= (LoadEntry const & other) const
{
    ASSERT_IFNOT(values_.size() == other.values_.size(), "Cannot compare two LoadEntry with different size");
    bool ret = true;
    for (std::size_t i = 0; i < values_.size(); ++i)
    {
        if (values_[i] < other.values_[i])
        {
            ret = false;
            break;
        }
    }

    return ret;
}

bool LoadEntry::operator <= (LoadEntry const & other) const
{
    ASSERT_IFNOT(values_.size() == other.values_.size(), "Cannot compare two LoadEntry with different size");
    bool ret = true;
    for (std::size_t i = 0; i < values_.size(); ++i)
    {
        if (values_[i] > other.values_[i])
        {
            ret = false;
            break;
        }
    }

    return ret;
}

bool LoadEntry::operator == (LoadEntry const & other) const
{
    ASSERT_IFNOT(values_.size() == other.values_.size(), "Cannot compare two LoadEntry with different size");
    bool ret = true;
    for (std::size_t i = 0; i < values_.size(); ++i)
    {
        if (values_[i] != other.values_[i])
        {
            ret = false;
            break;
        }
    }

    return ret;
}

bool LoadEntry::operator != (LoadEntry const & other) const
{
    return !( *this == other);
}

void LoadEntry::WriteTo(TextWriter& writer, FormatOptions const&) const
{
        writer.Write(this->ToString());
}

std::wstring LoadEntry::ToString() const
{
    std::wstring output;
    StringWriter writer(output);
    for (std::size_t i = 0; i < values_.size(); ++i)
    {
        writer.Write("{0}:{1} ", i, values_[i]);
    }
    return output;
}
