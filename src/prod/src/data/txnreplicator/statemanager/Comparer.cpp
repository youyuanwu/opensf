// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "MetadataTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::StateManager;

std::int32_t Data::StateManager::Comparer::Compare(Metadata::SPtr const & itemOne, Metadata::SPtr const & itemTwo)
{
    return itemOne->Name->Get(KUriView::eRaw).Compare(itemTwo->Name->Get(KUriView::eRaw));
}

std::int32_t Data::StateManager::Comparer::Compare(Metadata::CSPtr const & itemOne, Metadata::CSPtr const & itemTwo)
{
    return itemOne->Name->Get(KUriView::eRaw).Compare(itemTwo->Name->Get(KUriView::eRaw));
}

bool Data::StateManager::Comparer::Equals(KUri::CSPtr const & keyOne, KUri::CSPtr const & keyTwo)
{
    return *keyOne == *keyTwo;
}

bool Data::StateManager::Comparer::Equals(KString::CSPtr const & keyOne, KString::CSPtr const & keyTwo)
{
    return *keyOne == *keyTwo;
}
