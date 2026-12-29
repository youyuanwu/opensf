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

        static ktl::StatusCode FabricSerializableStream::Create(IFabricSerializableStream ** outPtr, IFabricStreamUPtr && stream = IFabricStreamUPtr());

        virtual ktl::StatusCode QueryInterface(
             opensf::guid&  InterfaceId,
            void **Interface
            );

        virtual std::int32_t AddRef();
        virtual std::int32_t Release();

        std::uint32_t Size() const override;

        virtual ktl::StatusCode WriteStartType();

        virtual ktl::StatusCode ReadStartType();

        virtual ktl::StatusCode WriteEndType(FabricCompletionCallback completionCallback = nullptr, void * state = nullptr);

        virtual ktl::StatusCode ReadEndType();

        virtual ktl::StatusCode WriteSerializable(IFabricSerializable * object);

        virtual ktl::StatusCode ReadSerializable(IFabricSerializable * object);

        virtual ktl::StatusCode WriteSerializableArray(/* count elements */ IFabricSerializable ** field, std::uint32_t count);

        virtual ktl::StatusCode ReadSerializableArray(/* count elements */ IFabricSerializable ** field, std::uint32_t & count);

        virtual ktl::StatusCode ReadSerializableAsPointer(IFabricSerializable ** pointer, FabricActivatorFunction activator);

        virtual ktl::StatusCode ReadRawBytes(std::uint32_t size, /* size elements */ void * destination);
        ktl::StatusCode WriteRawBytes(std::uint32_t size, void const* source) override;

        virtual ktl::StatusCode WriteBool(bool field);

        virtual ktl::StatusCode ReadBool(bool & field);

        virtual ktl::StatusCode WriteBoolArray(/* count elements */ bool * field, std::uint32_t count);

        virtual ktl::StatusCode ReadBoolArray(/* count elements */ bool * field, std::uint32_t & count);

        virtual ktl::StatusCode WriteChar(char field);

        virtual ktl::StatusCode ReadChar(char & field);

        virtual ktl::StatusCode WriteCharArray(/* count elements */ char * field, std::uint32_t count);

        virtual ktl::StatusCode ReadCharArray(/* count elements */ char * field, std::uint32_t & count);

        virtual ktl::StatusCode WriteUChar(std::uint8_t field);

        virtual ktl::StatusCode ReadUChar(std::uint8_t & field);

        virtual ktl::StatusCode WriteUCharArray(/* count elements */ std::uint8_t * field, std::uint32_t count);

        virtual ktl::StatusCode ReadUCharArray(/* optional, count elements */ std::uint8_t * field, std::uint32_t & count);

        virtual ktl::StatusCode WriteShort(std::int16_t field);

        virtual ktl::StatusCode ReadShort(std::int16_t & field);

        virtual ktl::StatusCode WriteShortArray(/* count elements */ std::int16_t * field, std::uint32_t count);

        virtual ktl::StatusCode ReadShortArray(/* count elements */ std::int16_t * field, std::uint32_t & count);

        virtual ktl::StatusCode WriteUShort(std::uint16_t field);

        virtual ktl::StatusCode ReadUShort(std::uint16_t & field);

        virtual ktl::StatusCode WriteUShortArray(/* count elements */ std::uint16_t * field, std::uint32_t count);

        virtual ktl::StatusCode ReadUShortArray(/* count elements */ std::uint16_t * field, std::uint32_t & count);

        virtual ktl::StatusCode WriteInt32(std::int32_t field);

        virtual ktl::StatusCode ReadInt32(std::int32_t & field);

        virtual ktl::StatusCode WriteInt32Array(/* count elements */ std::int32_t * field, std::uint32_t count);

        virtual ktl::StatusCode ReadInt32Array(/* count elements */ std::int32_t * field, std::uint32_t & count);

        virtual ktl::StatusCode WriteUInt32(std::uint32_t field);

        virtual ktl::StatusCode ReadUInt32(std::uint32_t & field);

        virtual ktl::StatusCode WriteUInt32Array(/* count elements */ std::uint32_t * field, std::uint32_t count);

        virtual ktl::StatusCode ReadUInt32Array(/* count elements */ std::uint32_t * field, std::uint32_t & count);

        virtual ktl::StatusCode WriteInt64(std::int64_t field);

        virtual ktl::StatusCode ReadInt64(std::int64_t & field);

        virtual ktl::StatusCode WriteInt64Array(/* count elements */ std::int64_t * field, std::uint32_t count);

        virtual ktl::StatusCode ReadInt64Array(/* count elements */ std::int64_t * field, std::uint32_t & count);

        virtual ktl::StatusCode WriteUInt64(std::uint64_t field);

        virtual ktl::StatusCode ReadUInt64(std::uint64_t & field);

        virtual ktl::StatusCode WriteUInt64Array(/* count elements */ std::uint64_t * field, std::uint32_t count);

        virtual ktl::StatusCode ReadUInt64Array(/* count elements */ std::uint64_t * field, std::uint32_t & count);

        virtual ktl::StatusCode WriteGuid(opensf::guid field);

        virtual ktl::StatusCode ReadGuid(opensf::guid & field);

        virtual ktl::StatusCode WriteGuidArray(/* count elements */ opensf::guid * field, std::uint32_t count);

        virtual ktl::StatusCode ReadGuidArray(/* count elements */ opensf::guid * field, std::uint32_t & count);

        virtual ktl::StatusCode WriteDouble(double field);

        virtual ktl::StatusCode ReadDouble(double & field);

        virtual ktl::StatusCode WriteDoubleArray(double * field, std::uint32_t count);

        virtual ktl::StatusCode ReadDoubleArray(/* optional, count elements */ double * field, std::uint32_t & count);

        virtual ktl::StatusCode WritePointer(IFabricSerializable * field);

        virtual ktl::StatusCode ReadPointer(IFabricSerializable ** field, FabricActivatorFunction activator);

        virtual ktl::StatusCode WritePointerArray(/* count elements */ IFabricSerializable ** field, std::uint32_t count);

        virtual ktl::StatusCode ReadPointerArray(/* count elements */ IFabricSerializable ** field, FabricActivatorFunction activator, std::uint32_t & count);
    
        virtual ktl::StatusCode WriteString(opensf::utf16::code_unit * field, std::uint32_t count);

        virtual ktl::StatusCode ReadString(/* optional, count elements */ opensf::utf16::code_unit * field, std::uint32_t & count);

        //virtual NTSTATUS WriteStringArray(__in WCHAR * field, __in ULONG count);

        //virtual NTSTATUS ReadStringArray(__out WCHAR * field, __inout ULONG & count);

        virtual ktl::StatusCode WriteByteArrayNoCopy(FabricIOBuffer const * buffers, std::uint32_t count, std::uint32_t flags);

        virtual ktl::StatusCode ReadByteArrayNoCopy(/* count elements */ FabricIOBuffer * bytes, std::uint32_t & count);


        virtual ktl::StatusCode SeekToBegin();

        virtual ktl::StatusCode SeekToEnd();

        ktl::StatusCode Seek(std::uint32_t offset) override;
        std::uint32_t Position() const override;

        ktl::StatusCode GetNextBuffer(FabricIOBuffer & buffer, bool & isExtensionData) override;

        ktl::StatusCode GetAllBuffers(FabricIOBuffer* bufferArray, size_t & count) const override;

        virtual ktl::StatusCode InvokeCallbacks();

        ~FabricSerializableStream();

    private:

        FabricSerializableStream();

        FabricSerializableStream(IFabricStreamUPtr && stream);

        ktl::StatusCode WriteUInt32WithNoMetaData(std::uint32_t value);

        ktl::StatusCode ReadUInt32WithNoMetaData(std::uint32_t & value);

        ktl::StatusCode WriteMetadata(FabricSerializationTypes::Enum value);

        ktl::StatusCode ReadMetadata(FabricSerializationTypes::Enum & value);

        ktl::StatusCode SeekToLastMetadataPosition();

        ktl::StatusCode SkipCompressedValue(std::uint32_t maxedSkippedBytes);

        ktl::StatusCode ReadUnknownData();

        ktl::StatusCode ReadUnknownDataSingleValue(FabricSerializationTypes::Enum readMetadata);

        ktl::StatusCode ReadUnknownDataArray(FabricSerializationTypes::Enum readMetadata);

        ktl::StatusCode WriteUnknownDataInExtraScopes();

        ktl::StatusCode ReadSerializableArrayInternal(/* optional, count elements */ IFabricSerializable ** field, std::uint32_t & count, bool noRead = false);

        ktl::StatusCode ReadPointerArrayInternal(/* count elements */ IFabricSerializable ** field, FabricActivatorFunction activator, std::uint32_t & count, bool noRead = false);

        ktl::StatusCode ReadUnknownObject();

        template <class T, FabricSerializationTypes::Enum ST>
        ktl::StatusCode WriteBlittableValue(T field);

        template <class T, FabricSerializationTypes::Enum ST>
        ktl::StatusCode ReadBlittableValue(T & field);

        template <class T, FabricSerializationTypes::Enum ST>
        ktl::StatusCode WriteBlittableArray(T * field, std::uint32_t count);

        template <class T, FabricSerializationTypes::Enum ST>
        ktl::StatusCode ReadBlittableArray(/* optional, count elements */ T * field, std::uint32_t & count, bool noRead = false);

        template <class T, FabricSerializationTypes::Enum ST, class Compressor>
        ktl::StatusCode WriteCompressableValue(T field);

        template <class T, FabricSerializationTypes::Enum ST, class Compressor>
        ktl::StatusCode ReadCompressableValue(T & field);

        template <class T, FabricSerializationTypes::Enum ST, class Compressor>
        ktl::StatusCode WriteCompressableArray(/* count elements */ T * field, std::uint32_t count);

        template <class T, FabricSerializationTypes::Enum ST, class Compressor>
        ktl::StatusCode ReadCompressableArray(/* optional, count elements */ T * field, std::uint32_t & count, bool noRead = false);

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

            std::uint32_t size;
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

            ObjectContext(IFabricSerializable * object, ObjectHeader header, std::uint32_t headerPosition)
                : object_(object)
                , header_(header)
                , headerPosition_(headerPosition)
                , currentScope_(0)
            {
            }

            IFabricSerializable * object_;
            std::uint32_t headerPosition_;
            std::uint32_t currentScope_;
            ObjectHeader header_;
        };

        ktl::StatusCode ReadSerializableInternal(IFabricSerializable * object, ObjectContext context);

        ktl::StatusCode PushObject(IFabricSerializable * object);

        ktl::StatusCode PopObject(IFabricSerializable ** object);

        ktl::StatusCode CurrentObjectContext(ObjectContext ** context);

        IFabricStreamUPtr _stream;
        std::uint32_t _lastMetadataPosition;
        std::vector<ObjectContext> _objectStack;
        volatile std::int32_t _noCopyIndex;
        std::atomic<std::int32_t> _RefCount;
    };
}
