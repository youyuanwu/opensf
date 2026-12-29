// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "ikbase.h"

namespace Serialization
{
    __interface IFabricSerializableStream : public IKBase
    {
        virtual ktl::StatusCode WriteStartType() = 0;

        virtual ktl::StatusCode ReadStartType() = 0;

        virtual std::uint32_t Size() const = 0;

        virtual ktl::StatusCode WriteEndType(FabricCompletionCallback completionCallback = nullptr, void * state = nullptr) = 0;

        virtual ktl::StatusCode ReadEndType() = 0;

        virtual ktl::StatusCode WriteSerializable(IFabricSerializable * object) = 0;

        virtual ktl::StatusCode ReadSerializable(IFabricSerializable * object) = 0;

        virtual ktl::StatusCode ReadSerializableAsPointer(IFabricSerializable ** pointer, FabricActivatorFunction activator) = 0;

        virtual ktl::StatusCode WriteSerializableArray(IFabricSerializable ** field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadSerializableArray(IFabricSerializable ** field, std::uint32_t & count) = 0;

        virtual ktl::StatusCode ReadRawBytes(std::uint32_t size, /* size elements */ void * destination) = 0;

        virtual ktl::StatusCode WriteBool(bool field) = 0;

        virtual ktl::StatusCode ReadBool(bool & field) = 0;

        virtual ktl::StatusCode WriteBoolArray(bool * field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadBoolArray(bool * field, std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteChar(char field) = 0;

        virtual ktl::StatusCode ReadChar(char & field) = 0;

        virtual ktl::StatusCode WriteCharArray(char * field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadCharArray(char * field, std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteUChar(std::uint8_t field) = 0;

        virtual ktl::StatusCode ReadUChar(std::uint8_t & field) = 0;

        virtual ktl::StatusCode WriteUCharArray(std::uint8_t * field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadUCharArray(std::uint8_t * field, std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteShort(std::int16_t field) = 0;

        virtual ktl::StatusCode ReadShort(std::int16_t & field) = 0;

        virtual ktl::StatusCode WriteShortArray(std::int16_t * field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadShortArray(std::int16_t * field, std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteUShort(std::uint16_t field) = 0;

        virtual ktl::StatusCode ReadUShort(std::uint16_t & field) = 0;

        virtual ktl::StatusCode WriteUShortArray(std::uint16_t * field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadUShortArray(std::uint16_t * field, std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteInt32(std::int32_t field) = 0;

        virtual ktl::StatusCode ReadInt32(std::int32_t & field) = 0;

        virtual ktl::StatusCode WriteInt32Array(std::int32_t * field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadInt32Array(std::int32_t * field, std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteUInt32(std::uint32_t field) = 0;

        virtual ktl::StatusCode ReadUInt32(std::uint32_t & field) = 0;

        virtual ktl::StatusCode WriteUInt32Array(std::uint32_t * field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadUInt32Array(std::uint32_t * field, std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteInt64(std::int64_t field) = 0;

        virtual ktl::StatusCode ReadInt64(std::int64_t & field) = 0;

        virtual ktl::StatusCode WriteInt64Array(std::int64_t * field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadInt64Array(std::int64_t * field, std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteUInt64(std::uint64_t field) = 0;

        virtual ktl::StatusCode ReadUInt64(std::uint64_t & field) = 0;

        virtual ktl::StatusCode WriteUInt64Array(std::uint64_t * field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadUInt64Array(std::uint64_t * field, std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteGuid(opensf::guid field) = 0;

        virtual ktl::StatusCode ReadGuid(opensf::guid & field) = 0;

        virtual ktl::StatusCode WriteGuidArray(opensf::guid * field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadGuidArray(opensf::guid * field, std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteDouble(double field) = 0;

        virtual ktl::StatusCode ReadDouble(double & field) = 0;

        virtual ktl::StatusCode WriteDoubleArray(double * field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadDoubleArray(double * field, std::uint32_t & count) = 0;

        virtual ktl::StatusCode WritePointer(IFabricSerializable * field) = 0;

        virtual ktl::StatusCode ReadPointer(IFabricSerializable ** field, FabricActivatorFunction activator) = 0;

        virtual ktl::StatusCode WritePointerArray(IFabricSerializable ** field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadPointerArray(IFabricSerializable ** field, FabricActivatorFunction activator, std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteString(opensf::utf16::code_unit * field, std::uint32_t count) = 0;

        virtual ktl::StatusCode ReadString(opensf::utf16::code_unit * field, std::uint32_t & count) = 0;

        //virtual NTSTATUS WriteStringArray(__in WCHAR * field, __in ULONG count) = 0;

        //virtual NTSTATUS ReadStringArray(__out WCHAR * field, __inout ULONG & count) = 0;



        virtual ktl::StatusCode WriteByteArrayNoCopy(FabricIOBuffer const * buffers, std::uint32_t count, std::uint32_t flags) = 0;

        virtual ktl::StatusCode ReadByteArrayNoCopy(FabricIOBuffer * bytes, std::uint32_t & count) = 0;

        virtual ktl::StatusCode WriteRawBytes(std::uint32_t size, void const* source) = 0;

        virtual ktl::StatusCode SeekToBegin() = 0;

        virtual ktl::StatusCode SeekToEnd() = 0;

        virtual ktl::StatusCode Seek(std::uint32_t offset) = 0;

        virtual std::uint32_t Position() const = 0;

        virtual ktl::StatusCode GetNextBuffer(FabricIOBuffer & buffer, bool & isExtensionData) = 0;

        virtual ktl::StatusCode GetAllBuffers(FabricIOBuffer* bufferArray, size_t & count) const = 0;

        virtual ktl::StatusCode InvokeCallbacks() = 0;
    };

    typedef KUniquePtr<IFabricSerializableStream, IKBaseDeleter<IFabricSerializableStream>> IFabricSerializableStreamUPtr;
}

