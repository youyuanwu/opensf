// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

#include <Serialization.h>

import std;

using namespace Serialization;

FabricSerializable::FabricSerializable() = default;
FabricSerializable::~FabricSerializable() = default;
FabricSerializable::FabricSerializable(/* [in] */ FabricSerializable&&) = default;
FabricSerializable& FabricSerializable::operator=(/* [in] */ FabricSerializable&&) = default;

FabricSerializable::FabricSerializable(/* [in] */ FabricSerializable const& other)
{
    *this = other;
}

FabricSerializable& FabricSerializable::operator=(/* [in] */ FabricSerializable const& other)
{
    if (this != &other)
    {
        try
        {
            unknownScopeData_ = other.unknownScopeData_ ? std::make_unique<Scopes>(*other.unknownScopeData_) : nullptr;
        }
        catch (std::bad_alloc const&) { SetStatus(STATUS_INSUFFICIENT_RESOURCES); }
    }
    return *this;
}

bool FabricSerializable::operator==(/* [in] */ FabricSerializable const& other) const
{
    if (!unknownScopeData_ || !other.unknownScopeData_) { return unknownScopeData_ == other.unknownScopeData_; }
    return *unknownScopeData_ == *other.unknownScopeData_;
}

ktl::StatusCode FabricSerializable::GetTypeInformation(/* [out] */ FabricTypeInformation& typeInformation) const
{
    typeInformation.Clear();
    return STATUS_SUCCESS;
}

ktl::StatusCode FabricSerializable::Write(/* [in] */ IFabricSerializableStream*) { return STATUS_SUCCESS; }
ktl::StatusCode FabricSerializable::Read(/* [in] */ IFabricSerializableStream*) { return STATUS_SUCCESS; }

ktl::StatusCode FabricSerializable::GetUnknownData(/* [in] */ std::uint32_t scope, /* [out] */ FabricIOBuffer& data)
{
    data.Clear();
    if (!unknownScopeData_ || scope >= unknownScopeData_->size()) { return K_STATUS_NO_MORE_UNKNOWN_BUFFERS; }
    auto& bytes = (*unknownScopeData_)[scope];
    data.buffer = bytes.data();
    data.length = static_cast<std::uint32_t>(bytes.size());
    return STATUS_SUCCESS;
}

ktl::StatusCode FabricSerializable::SetUnknownData(/* [in] */ std::uint32_t scope, /* [in] */ FabricIOBuffer buffer)
{
    if (!buffer.buffer || !buffer.length) { return STATUS_INVALID_PARAMETER; }
    try
    {
        std::vector<std::uint8_t> bytes(buffer.buffer, buffer.buffer + buffer.length);
        if (!unknownScopeData_) { unknownScopeData_ = std::make_unique<Scopes>(); }
        if (scope >= unknownScopeData_->size()) { unknownScopeData_->resize(size_t(scope) + 1); }
        (*unknownScopeData_)[scope] = std::move(bytes);
        return STATUS_SUCCESS;
    }
    catch (std::bad_alloc const&) { return STATUS_INSUFFICIENT_RESOURCES; }
}
