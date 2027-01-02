// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FormatHandler.h"
#include "Common/ScopedHeap.h"
#include "Common/StringCollection.h"
#include "ServiceModel/PublicApiList.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.fabrictypes.internal;
import opensf.servicemodel.manifest;

using namespace Common;
using namespace ServiceModel;


void StringList::ToPublicAPI(
    /* [in] */ Common::ScopedHeap & heap,
    /* [in] */ Common::StringCollection const& stringCollection,
    /* [out] */ FABRIC_STRING_LIST & publicDescription)
{
    auto const count = CheckedPublicApiCount(stringCollection.size());
    std::span<wchar_t const *> items;
    if (count != 0)
    {
        items = heap.AddArray<wchar_t const *>(count);
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            items[i] = heap.AddString(stringCollection[i]);
        }
    }
    publicDescription.Count = count;
    publicDescription.Items = items.data();
}

Common::ErrorCode StringList::FromPublicApi(/* [in] */ FABRIC_STRING_LIST const &publicStringList, /* [out] */ Common::StringCollection & stringCollection)
{
    for (std::uint32_t i = 0; i < publicStringList.Count; ++i)
    {
        stringCollection.push_back(std::wstring(publicStringList.Items[i]));
    }

    return ErrorCode::Success();
}

void StringList::WriteTo(
    /* [in] */ Common::TextWriter & w,
    std::wstring const & stringCollectionDescription,
    Common::StringCollection const & v)
{
    w << stringCollectionDescription << " = { ";
    for (auto it = v.begin(); it != v.end(); ++it)
    {
        w << *it << " ";
    }
    w << "} ";
}

std::wstring StringList::ToString(
    std::wstring const & stringCollectionDescription,
    Common::StringCollection const & v)
{
    std::wstring collectionContent = wformatString("{0} = { ", stringCollectionDescription);
    for (auto it = v.begin(); it != v.end(); ++it)
    {
        collectionContent.append(*it);
        collectionContent.append(L" ");
    }
    collectionContent.append(L"} ");
    return collectionContent;
}
