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
    /* [in] */ KUri const & name,
    /* [in] */ KString const & typeString,
    /* [in] */ TxnReplicator::IStateProvider2 & stateProvider,
    /* [in][optional] */ Utilities::OperationData const * const initializationParameters,
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ std::int64_t parentId,
    /* [in] */ MetadataMode::Enum metadataMode,
    /* [in] */ bool transientCreate,
    /* [in] */ KAllocator& allocator,
    /* [out] */ SPtr & result) noexcept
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
    /* [in] */ KUri const & name,
    /* [in] */ KString const & typeString,
    /* [in] */ TxnReplicator::IStateProvider2 & stateProvider,
    /* [in][optional] */ Utilities::OperationData const * const initializationParameters,
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ std::int64_t parentId,
    /* [in] */ FABRIC_SEQUENCE_NUMBER createLSN,
    /* [in] */ FABRIC_SEQUENCE_NUMBER deleteLSN,
    /* [in] */ MetadataMode::Enum metadataMode,
    /* [in] */ bool transientCreate,
    /* [in] */ KAllocator& allocator,
    /* [out] */ SPtr & result) noexcept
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
    /* [in] */ KUri const & name,
    /* [in] */ KString const & typeString,
    /* [in] */ TxnReplicator::IStateProvider2 & stateProvider,
    /* [in][optional] */ Utilities::OperationData const * const initializationParameters,
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ std::int64_t parentId,
    /* [in] */ FABRIC_SEQUENCE_NUMBER createLSN,
    /* [in] */ FABRIC_SEQUENCE_NUMBER deleteLSN,
    /* [in] */ MetadataMode::Enum metadataMode,
    /* [in] */ bool transientCreate,
    /* [in] */ KAllocator& allocator,
    /* [out] */ CSPtr & result) noexcept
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
    /* [in] */ SerializableMetadata const & metadata,
    /* [in] */ TxnReplicator::IStateProvider2 & stateProvider,
    /* [in] */ bool transientCreate,
    /* [in] */ KAllocator & allocator,
    /* [out] */ SPtr & result) noexcept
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

void Metadata::put_TransactionId(/* [in] */ std::int64_t value)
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

void Metadata::put_CreateLSN(/* [in] */ FABRIC_SEQUENCE_NUMBER value)
{
    createLSN_ = value;
}

FABRIC_SEQUENCE_NUMBER Metadata::get_DeleteLSN() const
{
    return deleteLSN_;
}

void Metadata::put_DeleteLSN(/* [in] */ FABRIC_SEQUENCE_NUMBER deleteLSN)
{
    deleteLSN_ = deleteLSN;
}

MetadataMode::Enum  Metadata::get_MetadataMode() const
{
    return metadataMode_;
}

void Metadata::put_MetadataMode(/* [in] */ MetadataMode::Enum metadataMode)
{
    metadataMode_ = metadataMode;
}

bool Metadata::get_TransientCreate() const
{
    return transientCreate_;
}

void Metadata::put_TransientCreate(/* [in] */ bool value)
{
    transientCreate_ = value;
}

bool Metadata::get_TransientDelete() const
{
    return transientDelete_;
}

void Metadata::put_TransientDelete(/* [in] */ bool value)
{
    transientDelete_ = value;
}

Metadata::Metadata(
    /* [in] */ KUri const & name,
    /* [in] */ KString const & typeString,
    /* [in] */ TxnReplicator::IStateProvider2 & stateProvider,
    /* [in][optional] */ Utilities::OperationData const * const initializationParameters,
    /* [in] */ std::int64_t stateProviderId,
    /* [in] */ std::int64_t parentId,
    /* [in] */ FABRIC_SEQUENCE_NUMBER createLSN,
    /* [in] */ FABRIC_SEQUENCE_NUMBER deleteLSN,
    /* [in] */ MetadataMode::Enum metadataMode,
    /* [in] */ bool transientCreate) noexcept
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
