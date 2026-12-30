// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/ScopedHeap.h"

import std;
import opensf.common.formatting;
import opensf.fabrictypes;
import opensf.servicemodel.queryresults;

using namespace std;
using namespace Common;
using namespace ServiceModel;

ProvisionedFabricConfigVersionQueryResultItem::ProvisionedFabricConfigVersionQueryResultItem()
    : configVersion_()
{
}

ProvisionedFabricConfigVersionQueryResultItem::ProvisionedFabricConfigVersionQueryResultItem(wstring const & configVersion)
    : configVersion_(configVersion)
{
}

void ProvisionedFabricConfigVersionQueryResultItem::ToPublicApi(
    /* [in] */ Common::ScopedHeap & heap,
    /* [out] */ FABRIC_PROVISIONED_CONFIG_VERSION_QUERY_RESULT_ITEM & publicQueryResult) const
{
    publicQueryResult.ConfigVersion = heap.AddString(configVersion_);
}

void ProvisionedFabricConfigVersionQueryResultItem::WriteTo(TextWriter& w, FormatOptions const &) const
{
    w.Write(ToString());
}

wstring ProvisionedFabricConfigVersionQueryResultItem::ToString() const
{
    return wformatString("ConfigVersion = '{0}'", configVersion_); 
}
