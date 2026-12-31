// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include "ikbase.h"

namespace Serialization
{
    __interface IFabricSerializableStream : public IKBase
    {
        virtual ktl::StatusCode WriteStartType() = 0;

        virtual ktl::StatusCode ReadStartType() = 0;

        virtual std::uint32_t Size() const = 0;

        virtual ktl::StatusCode WriteEndType(/* [in][optional] */ FabricCompletionCallback completionCallback = nullptr, /* [in][optional] */ void * state = nullptr) = 0;

        virtual ktl::StatusCode ReadEndType() = 0;

        virtual ktl::StatusCode WriteSerializable(/* [in] */ IFabricSerializable * object) = 0;

        virtual ktl::StatusCode ReadSerializable(/* [in] */ IFabricSerializable * object) = 0;

        virtual ktl::StatusCode ReadSerializableAsPointer(/* [out] */ IFabricSerializable ** pointer, /* [in] */ FabricActivatorFunction activator) = 0;

        virtual ktl::StatusCode WriteSerializableArray(/* [in] */ IFabricSerializable ** field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadSerializableArray(/* [in] */ IFabricSerializable ** field, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode ReadRawBytes(/* [in] */ std::uint32_t size, /* [out][size_is(size)] */ void * destination) = 0;

        virtual ktl::StatusCode WriteBool(/* [in] */ bool field) = 0;

        virtual ktl::StatusCode ReadBool(/* [out] */ bool & field) = 0;

        virtual ktl::StatusCode WriteBoolArray(/* [in] */ bool * field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadBoolArray(/* [out] */ bool * field, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteChar(/* [in] */ char field) = 0;

        virtual ktl::StatusCode ReadChar(/* [out] */ char & field) = 0;

        virtual ktl::StatusCode WriteCharArray(/* [in] */ char * field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadCharArray(/* [out] */ char * field, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteUChar(/* [in] */ std::uint8_t field) = 0;

        virtual ktl::StatusCode ReadUChar(/* [out] */ std::uint8_t & field) = 0;

        virtual ktl::StatusCode WriteUCharArray(/* [in] */ std::byte * field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadUCharArray(/* [out] */ std::byte * field, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteShort(/* [in] */ std::int16_t field) = 0;

        virtual ktl::StatusCode ReadShort(/* [out] */ std::int16_t & field) = 0;

        virtual ktl::StatusCode WriteShortArray(/* [in] */ std::int16_t * field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadShortArray(/* [out] */ std::int16_t * field, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteUShort(/* [in] */ std::uint16_t field) = 0;

        virtual ktl::StatusCode ReadUShort(/* [out] */ std::uint16_t & field) = 0;

        virtual ktl::StatusCode WriteUShortArray(/* [in] */ std::uint16_t * field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadUShortArray(/* [out] */ std::uint16_t * field, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteInt32(/* [in] */ std::int32_t field) = 0;

        virtual ktl::StatusCode ReadInt32(/* [out] */ std::int32_t & field) = 0;

        virtual ktl::StatusCode WriteInt32Array(/* [in] */ std::int32_t * field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadInt32Array(/* [out] */ std::int32_t * field, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteUInt32(/* [in] */ std::uint32_t field) = 0;

        virtual ktl::StatusCode ReadUInt32(/* [out] */ std::uint32_t & field) = 0;

        virtual ktl::StatusCode WriteUInt32Array(/* [in] */ std::uint32_t * field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadUInt32Array(/* [out] */ std::uint32_t * field, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteInt64(/* [in] */ std::int64_t field) = 0;

        virtual ktl::StatusCode ReadInt64(/* [out] */ std::int64_t & field) = 0;

        virtual ktl::StatusCode WriteInt64Array(/* [in] */ std::int64_t * field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadInt64Array(/* [out] */ std::int64_t * field, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteUInt64(/* [in] */ std::uint64_t field) = 0;

        virtual ktl::StatusCode ReadUInt64(/* [out] */ std::uint64_t & field) = 0;

        virtual ktl::StatusCode WriteUInt64Array(/* [in] */ std::uint64_t * field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadUInt64Array(/* [out] */ std::uint64_t * field, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteGuid(/* [in] */ opensf::guid field) = 0;

        virtual ktl::StatusCode ReadGuid(/* [out] */ opensf::guid & field) = 0;

        virtual ktl::StatusCode WriteGuidArray(/* [in] */ opensf::guid * field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadGuidArray(/* [out] */ opensf::guid * field, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteDouble(/* [in] */ double field) = 0;

        virtual ktl::StatusCode ReadDouble(/* [out] */ double & field) = 0;

        virtual ktl::StatusCode WriteDoubleArray(/* [in] */ double * field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadDoubleArray(/* [out] */ double * field, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode WritePointer(/* [in] */ IFabricSerializable * field) = 0;

        virtual ktl::StatusCode ReadPointer(/* [out] */ IFabricSerializable ** field, /* [in] */ FabricActivatorFunction activator) = 0;

        virtual ktl::StatusCode WritePointerArray(/* [in] */ IFabricSerializable ** field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadPointerArray(/* [out] */ IFabricSerializable ** field, /* [in] */ FabricActivatorFunction activator, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteString(/* [in] */ opensf::utf16::code_unit * field, /* [in] */ std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadString(/* [out] */ opensf::utf16::code_unit * field, /* [in][out] */ std::uint32_t & count) = 0;

        //virtual NTSTATUS WriteStringArray(__in WCHAR * field, __in ULONG count) = 0;

        //virtual NTSTATUS ReadStringArray(__out WCHAR * field, __inout ULONG & count) = 0;



        virtual ktl::StatusCode WriteByteArrayNoCopy(/* [in] */ FabricIOBuffer const * buffers, /* [in] */ std::uint32_t count, /* [in] */ std::uint32_t flags) = 0;

        virtual ktl::StatusCode ReadByteArrayNoCopy(/* [out] */ FabricIOBuffer * bytes, /* [in][out] */ std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteRawBytes(std::uint32_t size, void const* source) = 0;

        virtual ktl::StatusCode SeekToBegin() = 0;

        virtual ktl::StatusCode SeekToEnd() = 0;

        virtual ktl::StatusCode Seek(std::uint32_t offset) = 0;

        virtual std::uint32_t Position() const = 0;

        virtual ktl::StatusCode GetNextBuffer(/* [out] */ FabricIOBuffer & buffer, /* [out] */ bool & isExtensionData) = 0;

        virtual ktl::StatusCode GetAllBuffers(/* [out] */ FabricIOBuffer* bufferArray, /* [in][out] */ size_t & count) const = 0;

        virtual ktl::StatusCode InvokeCallbacks() = 0;
    };

    typedef KUniquePtr<IFabricSerializableStream, IKBaseDeleter<IFabricSerializableStream>> IFabricSerializableStreamUPtr;
}

