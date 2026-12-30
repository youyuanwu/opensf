// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "MetadataTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::StateManager;

std::int32_t Data::StateManager::Comparer::Compare(/* [in] */ Metadata::SPtr const & itemOne, /* [in] */ Metadata::SPtr const & itemTwo)
{
    return itemOne->Name->Get(KUriView::eRaw).Compare(itemTwo->Name->Get(KUriView::eRaw));
}

std::int32_t Data::StateManager::Comparer::Compare(/* [in] */ Metadata::CSPtr const & itemOne, /* [in] */ Metadata::CSPtr const & itemTwo)
{
    return itemOne->Name->Get(KUriView::eRaw).Compare(itemTwo->Name->Get(KUriView::eRaw));
}

bool Data::StateManager::Comparer::Equals(/* [in] */ KUri::CSPtr const & keyOne, /* [in] */ KUri::CSPtr const & keyTwo)
{
    return *keyOne == *keyTwo;
}

bool Data::StateManager::Comparer::Equals(/* [in] */ KString::CSPtr const & keyOne, /* [in] */ KString::CSPtr const & keyTwo)
{
    return *keyOne == *keyTwo;
}
