// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "MetadataTypes.h"

import std;
import opensf.common.tracing;

using namespace Data;
using namespace Data::StateManager;

ktl::StatusCode SerializableMetadata::Create(
    KUri const & name,
    KString const & typeString,
    std::int64_t stateProviderId,
    std::int64_t parentStateProviderId,
    FABRIC_SEQUENCE_NUMBER createLSN,
    FABRIC_SEQUENCE_NUMBER deleteLSN,
    MetadataMode::Enum metadataMode,
    KAllocator & allocator,
    Utilities::OperationData const * const initializationParameters,
    CSPtr & result) noexcept
{
    // EmptyStateProviderId is state manager id, thus state provider id can't be EmptyStateProviderId
    ASSERT_IFNOT(stateProviderId != Constants::EmptyStateProviderId, "Empty state provider id specified");

    result = _new(SERIALIZABLEMETADATA_TAG, allocator) SerializableMetadata(name, typeString, stateProviderId, parentStateProviderId, createLSN, deleteLSN, metadataMode, initializationParameters);

    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(result->Status()))
    {
        // null Result while fetching failure status with no extra AddRefs or Releases; should opt very well
        return (CSPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

ktl::StatusCode SerializableMetadata::Create(
    Metadata const & metadata,
    KAllocator & allocator,
    CSPtr & result) noexcept
{
    return Create(
        *metadata.Name,
        *metadata.TypeString,
        metadata.StateProviderId,
        metadata.ParentId,
        metadata.CreateLSN,
        metadata.DeleteLSN,
        metadata.MetadataMode,
        allocator,
        metadata.InitializationParameters.RawPtr(),
        result);
}

// Property
KUri::CSPtr SerializableMetadata::get_Name() const { return name_; }

KString::CSPtr SerializableMetadata::get_TypeString() const { return typeString_; }

Utilities::OperationData::CSPtr SerializableMetadata::get_InitializationParameters() const { return initializationParameters_; }

std::int64_t SerializableMetadata::get_StateProviderId() const { return stateProviderId_; }

std::int64_t SerializableMetadata::get_ParentStateProviderId() const { return parentStateProviderId_; }

FABRIC_SEQUENCE_NUMBER SerializableMetadata::get_CreateLSN() const { return createLSN_; }

FABRIC_SEQUENCE_NUMBER SerializableMetadata::get_DeleteLSN() const { return deleteLSN_; }

MetadataMode::Enum SerializableMetadata::get_MetadataMode() const { return metadataMode_; }

SerializableMetadata::SerializableMetadata(
    KUri const & name,
    KString const & typeString,
    std::int64_t stateProviderId,
    std::int64_t parentStateProviderId,
    FABRIC_SEQUENCE_NUMBER createLSN,
    FABRIC_SEQUENCE_NUMBER deleteLSN,
    MetadataMode::Enum metadataMode,
    Utilities::OperationData const * const initializationParameters) noexcept
    : KObject()
    , KShared()
    , name_(&name)
    , typeString_(&typeString)
    , stateProviderId_(stateProviderId)
    , parentStateProviderId_(parentStateProviderId)
    , createLSN_(createLSN)
    , deleteLSN_(deleteLSN)
    , metadataMode_(metadataMode) 
    , initializationParameters_(initializationParameters)
{
}

SerializableMetadata::~SerializableMetadata()
{
}
