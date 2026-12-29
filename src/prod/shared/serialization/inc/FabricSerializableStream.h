// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <vector>

namespace Serialization
{
    class FabricSerializableStream : public IFabricSerializableStream, public KObject<FabricSerializableStream>
    {
    public:
        typedef KUniquePtr<IFabricSerializableStream, IKBaseDeleter<IFabricSerializableStream>> UPtr;

        static NTSTATUS FabricSerializableStream::Create(IFabricSerializableStream ** outPtr, IFabricStreamUPtr && stream = IFabricStreamUPtr());

        virtual NTSTATUS QueryInterface(
             GUID&  InterfaceId,
            VOID **Interface
            );

        virtual LONG AddRef();
        virtual LONG Release();

        ULONG Size() const override;

        virtual NTSTATUS WriteStartType();

        virtual NTSTATUS ReadStartType();

        virtual NTSTATUS WriteEndType(FabricCompletionCallback completionCallback = nullptr, VOID * state = nullptr);

        virtual NTSTATUS ReadEndType();

        virtual NTSTATUS WriteSerializable(IFabricSerializable * object);

        virtual NTSTATUS ReadSerializable(IFabricSerializable * object);

        virtual NTSTATUS WriteSerializableArray(/* count elements */ IFabricSerializable ** field, ULONG count);

        virtual NTSTATUS ReadSerializableArray(/* count elements */ IFabricSerializable ** field, ULONG & count);

        virtual NTSTATUS ReadSerializableAsPointer(IFabricSerializable ** pointer, FabricActivatorFunction activator);

        virtual NTSTATUS ReadRawBytes(ULONG size, /* size elements */ VOID * destination);
        NTSTATUS WriteRawBytes(ULONG size, void const* source) override;

        virtual NTSTATUS WriteBool(bool field);

        virtual NTSTATUS ReadBool(bool & field);

        virtual NTSTATUS WriteBoolArray(/* count elements */ bool * field, ULONG count);

        virtual NTSTATUS ReadBoolArray(/* count elements */ bool * field, ULONG & count);

        virtual NTSTATUS WriteChar(CHAR field);

        virtual NTSTATUS ReadChar(CHAR & field);

        virtual NTSTATUS WriteCharArray(/* count elements */ CHAR * field, ULONG count);

        virtual NTSTATUS ReadCharArray(/* count elements */ CHAR * field, ULONG & count);

        virtual NTSTATUS WriteUChar(UCHAR field);

        virtual NTSTATUS ReadUChar(UCHAR & field);

        virtual NTSTATUS WriteUCharArray(/* count elements */ UCHAR * field, ULONG count);

        virtual NTSTATUS ReadUCharArray(/* optional, count elements */ UCHAR * field, ULONG & count);

        virtual NTSTATUS WriteShort(SHORT field);

        virtual NTSTATUS ReadShort(SHORT & field);

        virtual NTSTATUS WriteShortArray(/* count elements */ SHORT * field, ULONG count);

        virtual NTSTATUS ReadShortArray(/* count elements */ SHORT * field, ULONG & count);

        virtual NTSTATUS WriteUShort(USHORT field);

        virtual NTSTATUS ReadUShort(USHORT & field);

        virtual NTSTATUS WriteUShortArray(/* count elements */ USHORT * field, ULONG count);

        virtual NTSTATUS ReadUShortArray(/* count elements */ USHORT * field, ULONG & count);

        virtual NTSTATUS WriteInt32(LONG field);

        virtual NTSTATUS ReadInt32(LONG & field);

        virtual NTSTATUS WriteInt32Array(/* count elements */ LONG * field, ULONG count);

        virtual NTSTATUS ReadInt32Array(/* count elements */ LONG * field, ULONG & count);

        virtual NTSTATUS WriteUInt32(ULONG field);

        virtual NTSTATUS ReadUInt32(ULONG & field);

        virtual NTSTATUS WriteUInt32Array(/* count elements */ ULONG * field, ULONG count);

        virtual NTSTATUS ReadUInt32Array(/* count elements */ ULONG * field, ULONG & count);

        virtual NTSTATUS WriteInt64(LONG64 field);

        virtual NTSTATUS ReadInt64(LONG64 & field);

        virtual NTSTATUS WriteInt64Array(/* count elements */ LONG64 * field, ULONG count);

        virtual NTSTATUS ReadInt64Array(/* count elements */ LONG64 * field, ULONG & count);

        virtual NTSTATUS WriteUInt64(ULONG64 field);

        virtual NTSTATUS ReadUInt64(ULONG64 & field);

        virtual NTSTATUS WriteUInt64Array(/* count elements */ ULONG64 * field, ULONG count);

        virtual NTSTATUS ReadUInt64Array(/* count elements */ ULONG64 * field, ULONG & count);

        virtual NTSTATUS WriteGuid(GUID field);

        virtual NTSTATUS ReadGuid(GUID & field);

        virtual NTSTATUS WriteGuidArray(/* count elements */ GUID * field, ULONG count);

        virtual NTSTATUS ReadGuidArray(/* count elements */ GUID * field, ULONG & count);

        virtual NTSTATUS WriteDouble(DOUBLE field);

        virtual NTSTATUS ReadDouble(DOUBLE & field);

        virtual NTSTATUS WriteDoubleArray(DOUBLE * field, ULONG count);

        virtual NTSTATUS ReadDoubleArray(/* optional, count elements */ DOUBLE * field, ULONG & count);

        virtual NTSTATUS WritePointer(IFabricSerializable * field);

        virtual NTSTATUS ReadPointer(IFabricSerializable ** field, FabricActivatorFunction activator);

        virtual NTSTATUS WritePointerArray(/* count elements */ IFabricSerializable ** field, ULONG count);

        virtual NTSTATUS ReadPointerArray(/* count elements */ IFabricSerializable ** field, FabricActivatorFunction activator, ULONG & count);
    
        virtual NTSTATUS WriteString(WCHAR * field, ULONG count);

        virtual NTSTATUS ReadString(/* optional, count elements */ WCHAR * field, ULONG & count);

        //virtual NTSTATUS WriteStringArray(__in WCHAR * field, __in ULONG count);

        //virtual NTSTATUS ReadStringArray(__out WCHAR * field, __inout ULONG & count);

        virtual NTSTATUS WriteByteArrayNoCopy(FabricIOBuffer const * buffers, ULONG count, ULONG flags);

        virtual NTSTATUS ReadByteArrayNoCopy(/* count elements */ FabricIOBuffer * bytes, ULONG & count);


        virtual NTSTATUS SeekToBegin();

        virtual NTSTATUS SeekToEnd();

        NTSTATUS Seek(ULONG offset) override;
        ULONG Position() const override;

        NTSTATUS GetNextBuffer(FabricIOBuffer & buffer, bool & isExtensionData) override;

        NTSTATUS GetAllBuffers(FabricIOBuffer* bufferArray, size_t & count) const override;

        virtual NTSTATUS InvokeCallbacks();

        ~FabricSerializableStream();

    private:

        FabricSerializableStream();

        FabricSerializableStream(IFabricStreamUPtr && stream);

        NTSTATUS WriteUInt32WithNoMetaData(ULONG value);

        NTSTATUS ReadUInt32WithNoMetaData(ULONG & value);

        NTSTATUS WriteMetadata(FabricSerializationTypes::Enum value);

        NTSTATUS ReadMetadata(FabricSerializationTypes::Enum & value);

        NTSTATUS SeekToLastMetadataPosition();

        NTSTATUS SkipCompressedValue(ULONG maxedSkippedBytes);

        NTSTATUS ReadUnknownData();

        NTSTATUS ReadUnknownDataSingleValue(FabricSerializationTypes::Enum readMetadata);

        NTSTATUS ReadUnknownDataArray(FabricSerializationTypes::Enum readMetadata);

        NTSTATUS WriteUnknownDataInExtraScopes();

        NTSTATUS ReadSerializableArrayInternal(/* optional, count elements */ IFabricSerializable ** field, ULONG & count, bool noRead = false);

        NTSTATUS ReadPointerArrayInternal(/* count elements */ IFabricSerializable ** field, FabricActivatorFunction activator, ULONG & count, bool noRead = false);

        NTSTATUS ReadUnknownObject();

        template <class T, FabricSerializationTypes::Enum ST>
        NTSTATUS WriteBlittableValue(T field);

        template <class T, FabricSerializationTypes::Enum ST>
        NTSTATUS ReadBlittableValue(T & field);

        template <class T, FabricSerializationTypes::Enum ST>
        NTSTATUS WriteBlittableArray(T * field, ULONG count);

        template <class T, FabricSerializationTypes::Enum ST>
        NTSTATUS ReadBlittableArray(/* optional, count elements */ T * field, ULONG & count, bool noRead = false);

        template <class T, FabricSerializationTypes::Enum ST, class Compressor>
        NTSTATUS WriteCompressableValue(T field);

        template <class T, FabricSerializationTypes::Enum ST, class Compressor>
        NTSTATUS ReadCompressableValue(T & field);

        template <class T, FabricSerializationTypes::Enum ST, class Compressor>
        NTSTATUS WriteCompressableArray(/* count elements */ T * field, ULONG count);

        template <class T, FabricSerializationTypes::Enum ST, class Compressor>
        NTSTATUS ReadCompressableArray(/* optional, count elements */ T * field, ULONG & count, bool noRead = false);

        enum HeaderFlags : unsigned char
        {
            Empty                    = 0x00,
            ContainsTypeInformation  = 0x01,
            ContainsExtensionData    = 0x02,
        };

        struct ObjectHeader
        {
            ObjectHeader()
                : size(0)
                , flags(HeaderFlags::Empty)
            {
            }

            ULONG size;
            HeaderFlags flags;
        };

        struct ObjectContext
        {
            ObjectContext()
                : object_(nullptr)
                , header_()
                , headerPosition_(0)
                , currentScope_(0)
            {
            }

            ObjectContext(IFabricSerializable * object)
                : object_(object)
                , header_()
                , headerPosition_(0)
                , currentScope_(0)
            {
            }

            ObjectContext(IFabricSerializable * object, ObjectHeader header, ULONG headerPosition)
                : object_(object)
                , header_(header)
                , headerPosition_(headerPosition)
                , currentScope_(0)
            {
            }

            IFabricSerializable * object_;
            ULONG headerPosition_;
            ULONG currentScope_;
            ObjectHeader header_;
        };

        NTSTATUS ReadSerializableInternal(IFabricSerializable * object, ObjectContext context);

        NTSTATUS PushObject(IFabricSerializable * object);

        NTSTATUS PopObject(IFabricSerializable ** object);

        NTSTATUS CurrentObjectContext(ObjectContext ** context);

        IFabricStreamUPtr _stream;
        ULONG _lastMetadataPosition;
        std::vector<ObjectContext> _objectStack;
        volatile LONG _noCopyIndex;
        std::atomic<LONG> _RefCount;
    };
}
