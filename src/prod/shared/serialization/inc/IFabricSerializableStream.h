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
        virtual NTSTATUS WriteStartType() = 0;

        virtual NTSTATUS ReadStartType() = 0;

        virtual ULONG Size() const = 0;

        virtual NTSTATUS WriteEndType(FabricCompletionCallback completionCallback = nullptr, void * state = nullptr) = 0;

        virtual NTSTATUS ReadEndType() = 0;

        virtual NTSTATUS WriteSerializable(IFabricSerializable * object) = 0;

        virtual NTSTATUS ReadSerializable(IFabricSerializable * object) = 0;

        virtual NTSTATUS ReadSerializableAsPointer(IFabricSerializable ** pointer, FabricActivatorFunction activator) = 0;

        virtual NTSTATUS WriteSerializableArray(IFabricSerializable ** field, ULONG count) = 0;

        virtual NTSTATUS ReadSerializableArray(IFabricSerializable ** field, ULONG & count) = 0;

        virtual NTSTATUS ReadRawBytes(ULONG size, /* size elements */ VOID * destination) = 0;

        virtual NTSTATUS WriteBool(bool field) = 0;

        virtual NTSTATUS ReadBool(bool & field) = 0;

        virtual NTSTATUS WriteBoolArray(bool * field, ULONG count) = 0;

        virtual NTSTATUS ReadBoolArray(bool * field, ULONG & count) = 0;

        virtual NTSTATUS WriteChar(CHAR field) = 0;

        virtual NTSTATUS ReadChar(CHAR & field) = 0;

        virtual NTSTATUS WriteCharArray(CHAR * field, ULONG count) = 0;

        virtual NTSTATUS ReadCharArray(CHAR * field, ULONG & count) = 0;

        virtual NTSTATUS WriteUChar(UCHAR field) = 0;

        virtual NTSTATUS ReadUChar(UCHAR & field) = 0;

        virtual NTSTATUS WriteUCharArray(UCHAR * field, ULONG count) = 0;

        virtual NTSTATUS ReadUCharArray(UCHAR * field, ULONG & count) = 0;

        virtual NTSTATUS WriteShort(SHORT field) = 0;

        virtual NTSTATUS ReadShort(SHORT & field) = 0;

        virtual NTSTATUS WriteShortArray(SHORT * field, ULONG count) = 0;

        virtual NTSTATUS ReadShortArray(SHORT * field, ULONG & count) = 0;

        virtual NTSTATUS WriteUShort(USHORT field) = 0;

        virtual NTSTATUS ReadUShort(USHORT & field) = 0;

        virtual NTSTATUS WriteUShortArray(USHORT * field, ULONG count) = 0;

        virtual NTSTATUS ReadUShortArray(USHORT * field, ULONG & count) = 0;

        virtual NTSTATUS WriteInt32(LONG field) = 0;

        virtual NTSTATUS ReadInt32(LONG & field) = 0;

        virtual NTSTATUS WriteInt32Array(LONG * field, ULONG count) = 0;

        virtual NTSTATUS ReadInt32Array(LONG * field, ULONG & count) = 0;

        virtual NTSTATUS WriteUInt32(ULONG field) = 0;

        virtual NTSTATUS ReadUInt32(ULONG & field) = 0;

        virtual NTSTATUS WriteUInt32Array(ULONG * field, ULONG count) = 0;

        virtual NTSTATUS ReadUInt32Array(ULONG * field, ULONG & count) = 0;

        virtual NTSTATUS WriteInt64(LONG64 field) = 0;

        virtual NTSTATUS ReadInt64(LONG64 & field) = 0;

        virtual NTSTATUS WriteInt64Array(LONG64 * field, ULONG count) = 0;

        virtual NTSTATUS ReadInt64Array(LONG64 * field, ULONG & count) = 0;

        virtual NTSTATUS WriteUInt64(ULONG64 field) = 0;

        virtual NTSTATUS ReadUInt64(ULONG64 & field) = 0;

        virtual NTSTATUS WriteUInt64Array(ULONG64 * field, ULONG count) = 0;

        virtual NTSTATUS ReadUInt64Array(ULONG64 * field, ULONG & count) = 0;

        virtual NTSTATUS WriteGuid(GUID field) = 0;

        virtual NTSTATUS ReadGuid(GUID & field) = 0;

        virtual NTSTATUS WriteGuidArray(GUID * field, ULONG count) = 0;

        virtual NTSTATUS ReadGuidArray(GUID * field, ULONG & count) = 0;

        virtual NTSTATUS WriteDouble(DOUBLE field) = 0;

        virtual NTSTATUS ReadDouble(DOUBLE & field) = 0;

        virtual NTSTATUS WriteDoubleArray(DOUBLE * field, ULONG count) = 0;

        virtual NTSTATUS ReadDoubleArray(DOUBLE * field, ULONG & count) = 0;

        virtual NTSTATUS WritePointer(IFabricSerializable * field) = 0;

        virtual NTSTATUS ReadPointer(IFabricSerializable ** field, FabricActivatorFunction activator) = 0;

        virtual NTSTATUS WritePointerArray(IFabricSerializable ** field, ULONG count) = 0;

        virtual NTSTATUS ReadPointerArray(IFabricSerializable ** field, FabricActivatorFunction activator, ULONG & count) = 0;

        virtual NTSTATUS WriteString(WCHAR * field, ULONG count) = 0;

        virtual NTSTATUS ReadString(WCHAR * field, ULONG & count) = 0;

        //virtual NTSTATUS WriteStringArray(__in WCHAR * field, __in ULONG count) = 0;

        //virtual NTSTATUS ReadStringArray(__out WCHAR * field, __inout ULONG & count) = 0;



        virtual NTSTATUS WriteByteArrayNoCopy(FabricIOBuffer const * buffers, ULONG count, ULONG flags) = 0;

        virtual NTSTATUS ReadByteArrayNoCopy(FabricIOBuffer * bytes, ULONG & count) = 0;

        virtual NTSTATUS WriteRawBytes(ULONG size, void const* source) = 0;

        virtual NTSTATUS SeekToBegin() = 0;

        virtual NTSTATUS SeekToEnd() = 0;

        virtual NTSTATUS Seek(ULONG offset) = 0;

        virtual ULONG Position() const = 0;

        virtual NTSTATUS GetNextBuffer(FabricIOBuffer & buffer, bool & isExtensionData) = 0;

        virtual NTSTATUS GetAllBuffers(FabricIOBuffer* bufferArray, size_t & count) const = 0;

        virtual NTSTATUS InvokeCallbacks() = 0;
    };

    typedef KUniquePtr<IFabricSerializableStream, IKBaseDeleter<IFabricSerializableStream>> IFabricSerializableStreamUPtr;
}

