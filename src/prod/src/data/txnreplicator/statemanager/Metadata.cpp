// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "MetadataTypes.h"

import std;
import opensf.common.tracing;

using namespace Data;
using namespace Data::StateManager;

ktl::StatusCode Metadata::Create(
    KUri const & name,
    KString const & typeString,
    TxnReplicator::IStateProvider2 & stateProvider,
    Utilities::OperationData const * const initializationParameters,
    std::int64_t stateProviderId,
    std::int64_t parentId,
    MetadataMode::Enum metadataMode,
    bool transientCreate,
    KAllocator& allocator,
    SPtr & result) noexcept
{
    return Create(
        name, 
        typeString, 
        stateProvider, 
        initializationParameters, 
        stateProviderId, 
        parentId, 
        FABRIC_INVALID_SEQUENCE_NUMBER, 
        FABRIC_INVALID_SEQUENCE_NUMBER, 
        metadataMode, 
        transientCreate, 
        allocator, 
        result);
}

ktl::StatusCode Metadata::Create(
    KUri const & name,
    KString const & typeString,
    TxnReplicator::IStateProvider2 & stateProvider,
    Utilities::OperationData const * const initializationParameters,
    std::int64_t stateProviderId,
    std::int64_t parentId,
    FABRIC_SEQUENCE_NUMBER createLSN,
    FABRIC_SEQUENCE_NUMBER deleteLSN,
    MetadataMode::Enum metadataMode,
    bool transientCreate,
    KAllocator& allocator,
    SPtr & result) noexcept
{
    // Argument validation
    ASSERT_IFNOT(
        stateProviderId != Constants::EmptyStateProviderId,
        "Metadata: Create: StateProviderId should not be the same as StateManagerId. SPName: {0}, SPId: {1}",
        Utilities::ToStringLiteral(name),
        stateProviderId);

    result = _new(METADATA_TAG, allocator) Metadata(
        name, 
        typeString, 
        stateProvider, 
        initializationParameters, 
        stateProviderId, 
        parentId, 
        createLSN, 
        deleteLSN,
        metadataMode, 
        transientCreate);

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

ktl::StatusCode Metadata::Create(
    KUri const & name,
    KString const & typeString,
    TxnReplicator::IStateProvider2 & stateProvider,
    Utilities::OperationData const * const initializationParameters,
    std::int64_t stateProviderId,
    std::int64_t parentId,
    FABRIC_SEQUENCE_NUMBER createLSN,
    FABRIC_SEQUENCE_NUMBER deleteLSN,
    MetadataMode::Enum metadataMode,
    bool transientCreate,
    KAllocator& allocator,
    CSPtr & result) noexcept
{
    // Argument validation
    ASSERT_IFNOT(stateProviderId != Constants::EmptyStateProviderId, "Empty state provider id during metadata create");

    result = _new(METADATA_TAG, allocator) Metadata(
        name, 
        typeString, 
        stateProvider, 
        initializationParameters, 
        stateProviderId, 
        parentId, 
        createLSN, 
        deleteLSN, 
        metadataMode, 
        transientCreate);

    if (result == nullptr)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    if (!ktl::status::succeeded(result->Status()))
    {
        return (CSPtr(std::move(result)))->Status();
    }

    return STATUS_SUCCESS;
}

ktl::StatusCode Metadata::Create(
    SerializableMetadata const & metadata,
    TxnReplicator::IStateProvider2 & stateProvider,
    bool transientCreate,
    KAllocator & allocator,
    SPtr & result) noexcept
{
    return Create(
        *metadata.Name,
        *metadata.TypeString,
        stateProvider,
        metadata.InitializationParameters.RawPtr(),
        metadata.StateProviderId,
        metadata.ParentStateProviderId,
        metadata.CreateLSN,
        metadata.DeleteLSN,
        metadata.MetadataMode,
        transientCreate,
        allocator,
        result);
}

KUri::CSPtr Metadata::get_Name() const
{
    return name_;
}

KString::CSPtr Metadata::get_TypeString() const
{
    return typeString_;
}

TxnReplicator::IStateProvider2::SPtr Metadata::get_StateProvider() const
{
    return stateProvider_;
}

Data::Utilities::OperationData::CSPtr Metadata::get_InitializationParameters() const
{
    return initializationParameters_;
}

std::int64_t Metadata::get_StateProviderId() const
{
    return stateProviderId_;
}

std::int64_t Metadata::get_TransactionId() const
{
    return transactionId_;
}

void Metadata::put_TransactionId(std::int64_t value)
{
    transactionId_ = value;
}

std::int64_t Metadata::get_ParentId() const
{
    return parentId_;
}

FABRIC_SEQUENCE_NUMBER Metadata::get_CreateLSN() const
{
    return createLSN_;
}

void Metadata::put_CreateLSN(FABRIC_SEQUENCE_NUMBER value)
{
    createLSN_ = value;
}

FABRIC_SEQUENCE_NUMBER Metadata::get_DeleteLSN() const
{
    return deleteLSN_;
}

void Metadata::put_DeleteLSN(FABRIC_SEQUENCE_NUMBER deleteLSN)
{
    deleteLSN_ = deleteLSN;
}

MetadataMode::Enum  Metadata::get_MetadataMode() const
{
    return metadataMode_;
}

void Metadata::put_MetadataMode(MetadataMode::Enum metadataMode)
{
    metadataMode_ = metadataMode;
}

bool Metadata::get_TransientCreate() const
{
    return transientCreate_;
}

void Metadata::put_TransientCreate(bool value)
{
    transientCreate_ = value;
}

bool Metadata::get_TransientDelete() const
{
    return transientDelete_;
}

void Metadata::put_TransientDelete(bool value)
{
    transientDelete_ = value;
}

Metadata::Metadata(
    KUri const & name,
    KString const & typeString,
    TxnReplicator::IStateProvider2 & stateProvider,
    Utilities::OperationData const * const initializationParameters,
    std::int64_t stateProviderId,
    std::int64_t parentId,
    FABRIC_SEQUENCE_NUMBER createLSN,
    FABRIC_SEQUENCE_NUMBER deleteLSN,
    MetadataMode::Enum metadataMode,
    bool transientCreate) noexcept
: KObject()
, KShared()
, name_(&name)
, typeString_(&typeString)
, stateProvider_(&stateProvider)
, initializationParameters_(initializationParameters)
, stateProviderId_(stateProviderId)
, parentId_(parentId)
, metadataMode_(metadataMode)
, createLSN_(createLSN)
, deleteLSN_(deleteLSN)
, transientCreate_(transientCreate)
, transientDelete_(false)
{
}

Metadata::~Metadata()
{
}
