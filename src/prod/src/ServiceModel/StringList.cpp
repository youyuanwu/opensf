// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/FormatHandler.h"
#include "Common/IntegerTypes.h"
#include "Common/ScopedHeap.h"
#include "Common/StringCollection.h"

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.fabrictypes.internal;
import opensf.servicemodel.manifest;

using namespace std;
using namespace Common;
using namespace ServiceModel;


void StringList::ToPublicAPI(
    /* [in] */ Common::ScopedHeap & heap,
    /* [in] */ Common::StringCollection const& stringCollection,
    /* [out] */ Common::ReferencePointer<FABRIC_STRING_LIST> & referencePointer)
{
    auto count = stringCollection.size();
    referencePointer->Count = static_cast<uint32>(count);

    if (count > 0)
    {
        auto items = heap.AddArray<wchar_t const *>(count);

        for (size_t i = 0; i < items.GetCount(); ++i)
        {
            items[i] = heap.AddString(stringCollection[i]);
        }

        referencePointer->Items = items.GetRawArray();
    }
    else
    {
        referencePointer->Items = nullptr;
    }
}

Common::ErrorCode StringList::FromPublicApi(/* [in] */ FABRIC_STRING_LIST const &publicStringList, /* [out] */ Common::StringCollection & stringCollection)
{
    for (uint32 i = 0; i < publicStringList.Count; ++i)
    {
        stringCollection.push_back(wstring(publicStringList.Items[i]));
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
    wstring collectionContent = wformatString("{0} = { ", stringCollectionDescription);
    for (auto it = v.begin(); it != v.end(); ++it)
    {
        collectionContent.append(*it);
        collectionContent.append(L" ");
    }
    collectionContent.append(L"} ");
    return collectionContent;
}
