// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "MetadataTypes.h"

import std;
import opensf.common.tracing;

using namespace Data;
using namespace Data::StateManager;

ktl::StatusCode ActiveStateProviderEnumerator::Create(
    /* [in] */ IEnumerator<KeyValuePair<KUri::CSPtr, Metadata::SPtr>> & enumerator,
    /* [in] */ StateProviderFilterMode::FilterMode mode,
    /* [in] */ KAllocator & allocator,
    /* [out] */ SPtr & result)
{
    result = _new(ACTIVES_STATEPROVIDER_ENUMERATOR, allocator) ActiveStateProviderEnumerator(enumerator, mode);

    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(result->Status()))
    {
        return (SPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

KeyValuePair<KUri::CSPtr, Metadata::SPtr> ActiveStateProviderEnumerator::Current()
{
    KeyValuePair<KUri::CSPtr, Metadata::SPtr> current(enumerator_->Current().Key, enumerator_->Current().Value);
    return current;
}

bool ActiveStateProviderEnumerator::MoveNext()
{
    while (enumerator_->MoveNext())
    {
        if (mode_ == StateProviderFilterMode::FilterMode::All)
        {
            return true;
        }

        KeyValuePair<KUri::CSPtr, Metadata::SPtr> entry(enumerator_->Current());
        if ((entry.Value)->TransientCreate == (mode_ == StateProviderFilterMode::FilterMode::Transient))
        {
            return true;
        }
    }

    return false;
}

ActiveStateProviderEnumerator::ActiveStateProviderEnumerator(
    /* [in] */ IEnumerator<KeyValuePair<KUri::CSPtr, Metadata::SPtr>> & enumerator,
    /* [in] */ StateProviderFilterMode::FilterMode mode)
    : enumerator_(&enumerator)
    , mode_(mode)
{
}

ActiveStateProviderEnumerator::~ActiveStateProviderEnumerator()
{
}
