// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "VersionTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::TStore;
using namespace Data::Utilities;


StoreInitializationParameters::StoreInitializationParameters(
    /* [in] */ StoreBehavior storeBehavior,
    /* [in] */ bool allowReadableSecondary)
    : storeBehavior_(storeBehavior),
    allowReadableSecondary_(allowReadableSecondary),
    version_(SerializationVersion)
{
}

StoreInitializationParameters::~StoreInitializationParameters()
{
}

//reserved for fileproperties.h
ktl::StatusCode StoreInitializationParameters::Create(
    /* [in] */ KAllocator & allocator,
    /* [out] */ StoreInitializationParameters::SPtr & result)
{
    ktl::StatusCode status;
    SPtr output = _new(STOREINITPARAM_TAG, allocator) StoreInitializationParameters(StoreBehavior::SingleVersion, true);

    if (!output)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = output->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    result = std::move(output);
    return STATUS_SUCCESS;
}

ktl::StatusCode StoreInitializationParameters::Create(
    /* [in] */ KAllocator & allocator,
    /* [in] */ StoreBehavior storeBehavior,
    /* [in] */ bool allowReadableSecondary,
    /* [out] */ StoreInitializationParameters::SPtr & result)
{
    ktl::StatusCode status;
    SPtr output = _new(STOREINITPARAM_TAG, allocator) StoreInitializationParameters(storeBehavior, allowReadableSecondary);

    if (!output)
    {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    status = output->Status();
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    result = std::move(output);
    return STATUS_SUCCESS;
}


void StoreInitializationParameters::Write(/* [in] */ BinaryWriter & writer)
{
    // 'behavior' - byte
    writer.Write(storeBehaviorPropertyName_);
    VarInt::Write(writer, static_cast<std::uint32_t>(sizeof(unsigned char)));

    writer.Write((unsigned char)storeBehavior_);

    // 'readablesecondary' - bool
    writer.Write(allowReadableSecondaryPropertyName_);
    VarInt::Write(writer, static_cast<std::uint32_t>(sizeof(bool)));
    writer.Write(allowReadableSecondary_);
}

void StoreInitializationParameters::ReadProperty(
    /* [in] */ BinaryReader & reader,
    /* [in] */ KStringView const & property,
    /* [in] */ std::uint32_t valueSize)
{
    if (property == storeBehaviorPropertyName_)
    {
        unsigned char data = 0;
        reader.Read(data);
        storeBehavior_ = (StoreBehavior)data;
    }
    else if (property == allowReadableSecondaryPropertyName_)
    {
        reader.Read(allowReadableSecondary_);
    }
    else
    {
        FileProperties::ReadProperty(reader, property, valueSize);
    }
}

StoreInitializationParameters::SPtr StoreInitializationParameters::FromOperationData(
    /* [in] */ KAllocator& allocator,
    /* [in] */ OperationData const & initializationContext)
{
    KBuffer::SPtr bufferSPtr = const_cast<KBuffer *>(initializationContext[0].RawPtr());
    BinaryReader reader(*bufferSPtr, allocator);

    // Read and check the version first.  This is for future proofing - if the format dramatically changes,
    // we can change the serialization version and modify the serialization/deserialization code.
    // For now, we verify the version matches exactly the expected version.
    std::uint32_t version = 0;
    reader.Read(version);

    if (version != SerializationVersion)
    {
        //todo: throw InvalidDataException
        throw ktl::Exception(STATUS_INTERNAL_DB_CORRUPTION);
    }

    // Currently, the rest of the properties are serialized as [string, value] pairs (see ReadProperty and Write methods).
    BlockHandle::SPtr handleSPtr = nullptr;
    ktl::StatusCode status = BlockHandle::Create(sizeof(int), bufferSPtr->QuerySize() - sizeof(int), allocator, handleSPtr);
    Diagnostics::Validate(status);

    StoreInitializationParameters::SPtr initializationParametersSPtr = FileProperties::Read<StoreInitializationParameters>(reader, *handleSPtr, allocator);

    initializationParametersSPtr->Version = version;
    return initializationParametersSPtr;
}

OperationData::SPtr StoreInitializationParameters::ToOperationData(/* [in] */ KAllocator& allocator)
{
    OperationData::SPtr initParameters = OperationData::Create(allocator);

    BinaryWriter writer(allocator);
    // Always write the version first, so we can change the serialization code if necessary.
    writer.Write(version_);

    // Write the remainder of the properties as [string, value] pairs.
    Write(writer);

    KBuffer::SPtr bufferSPtr = writer.GetBuffer(0);
    initParameters->Append(*bufferSPtr);
    return initParameters;
}
