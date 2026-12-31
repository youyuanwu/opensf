// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include <vector>

namespace Serialization
{
    class FabricSerializableStream : public IFabricSerializableStream, public KObject<FabricSerializableStream>
    {
    public:
        typedef KUniquePtr<IFabricSerializableStream, IKBaseDeleter<IFabricSerializableStream>> UPtr;

        static ktl::StatusCode FabricSerializableStream::Create(/* [out] */ IFabricSerializableStream ** outPtr, /* [in][optional] */ IFabricStreamUPtr && stream = IFabricStreamUPtr());

        virtual ktl::StatusCode QueryInterface(
             /* [in] */ opensf::guid&  InterfaceId,
            /* [out] */ void **Interface
            );

        virtual std::int32_t AddRef();
        virtual std::int32_t Release();

        std::uint32_t Size() const override;

        virtual ktl::StatusCode WriteStartType();

        virtual ktl::StatusCode ReadStartType();

        virtual ktl::StatusCode WriteEndType(/* [in][optional] */ FabricCompletionCallback completionCallback = nullptr, /* [in][optional] */ void * state = nullptr);

        virtual ktl::StatusCode ReadEndType();

        virtual ktl::StatusCode WriteSerializable(/* [in] */ IFabricSerializable * object);

        virtual ktl::StatusCode ReadSerializable(/* [in] */ IFabricSerializable * object);

        virtual ktl::StatusCode WriteSerializableArray(/* [in][size_is(count)] */ IFabricSerializable ** field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadSerializableArray(/* [out][size_is(count)] */ IFabricSerializable ** field, /* [in][out] */ std::uint32_t & count);

        virtual ktl::StatusCode ReadSerializableAsPointer(/* [out] */ IFabricSerializable ** pointer, /* [in] */ FabricActivatorFunction activator);

        virtual ktl::StatusCode ReadRawBytes(/* [in] */ std::uint32_t size, /* [out][size_is(size)] */ void * destination);
        ktl::StatusCode WriteRawBytes(std::uint32_t size, void const* source) override;

        virtual ktl::StatusCode WriteBool(/* [in] */ bool field);

        virtual ktl::StatusCode ReadBool(/* [out] */ bool & field);

        virtual ktl::StatusCode WriteBoolArray(/* [in][size_is(count)] */ bool * field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadBoolArray(/* [out][size_is(count)] */ bool * field, /* [in][out] */ std::uint32_t & count);

        virtual ktl::StatusCode WriteChar(/* [in] */ char field);

        virtual ktl::StatusCode ReadChar(/* [out] */ char & field);

        virtual ktl::StatusCode WriteCharArray(/* [in][size_is(count)] */ char * field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadCharArray(/* [out][size_is(count)] */ char * field, /* [in][out] */ std::uint32_t & count);

        virtual ktl::StatusCode WriteUChar(/* [in] */ std::uint8_t field);

        virtual ktl::StatusCode ReadUChar(/* [out] */ std::uint8_t & field);

        virtual ktl::StatusCode WriteUCharArray(/* [in][size_is(count)] */ std::byte * field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadUCharArray(/* [out][optional][size_is(count)] */ std::byte * field, /* [in][out] */ std::uint32_t & count);

        virtual ktl::StatusCode WriteShort(/* [in] */ std::int16_t field);

        virtual ktl::StatusCode ReadShort(/* [out] */ std::int16_t & field);

        virtual ktl::StatusCode WriteShortArray(/* [in][size_is(count)] */ std::int16_t * field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadShortArray(/* [out][size_is(count)] */ std::int16_t * field, /* [in][out] */ std::uint32_t & count);

        virtual ktl::StatusCode WriteUShort(/* [in] */ std::uint16_t field);

        virtual ktl::StatusCode ReadUShort(/* [out] */ std::uint16_t & field);

        virtual ktl::StatusCode WriteUShortArray(/* [in][size_is(count)] */ std::uint16_t * field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadUShortArray(/* [out][size_is(count)] */ std::uint16_t * field, /* [in][out] */ std::uint32_t & count);

        virtual ktl::StatusCode WriteInt32(/* [in] */ std::int32_t field);

        virtual ktl::StatusCode ReadInt32(/* [out] */ std::int32_t & field);

        virtual ktl::StatusCode WriteInt32Array(/* [in][size_is(count)] */ std::int32_t * field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadInt32Array(/* [out][size_is(count)] */ std::int32_t * field, /* [in][out] */ std::uint32_t & count);

        virtual ktl::StatusCode WriteUInt32(/* [in] */ std::uint32_t field);

        virtual ktl::StatusCode ReadUInt32(/* [out] */ std::uint32_t & field);

        virtual ktl::StatusCode WriteUInt32Array(/* [in][size_is(count)] */ std::uint32_t * field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadUInt32Array(/* [out][size_is(count)] */ std::uint32_t * field, /* [in][out] */ std::uint32_t & count);

        virtual ktl::StatusCode WriteInt64(/* [in] */ std::int64_t field);

        virtual ktl::StatusCode ReadInt64(/* [out] */ std::int64_t & field);

        virtual ktl::StatusCode WriteInt64Array(/* [in][size_is(count)] */ std::int64_t * field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadInt64Array(/* [out][size_is(count)] */ std::int64_t * field, /* [in][out] */ std::uint32_t & count);

        virtual ktl::StatusCode WriteUInt64(/* [in] */ std::uint64_t field);

        virtual ktl::StatusCode ReadUInt64(/* [out] */ std::uint64_t & field);

        virtual ktl::StatusCode WriteUInt64Array(/* [in][size_is(count)] */ std::uint64_t * field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadUInt64Array(/* [out][size_is(count)] */ std::uint64_t * field, /* [in][out] */ std::uint32_t & count);

        virtual ktl::StatusCode WriteGuid(/* [in] */ opensf::guid field);

        virtual ktl::StatusCode ReadGuid(/* [out] */ opensf::guid & field);

        virtual ktl::StatusCode WriteGuidArray(/* [in][size_is(count)] */ opensf::guid * field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadGuidArray(/* [out][size_is(count)] */ opensf::guid * field, /* [in][out] */ std::uint32_t & count);

        virtual ktl::StatusCode WriteDouble(/* [in] */ double field);

        virtual ktl::StatusCode ReadDouble(/* [out] */ double & field);

        virtual ktl::StatusCode WriteDoubleArray(/* [in] */ double * field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadDoubleArray(/* [out][optional][size_is(count)] */ double * field, /* [in][out] */ std::uint32_t & count);

        virtual ktl::StatusCode WritePointer(/* [in] */ IFabricSerializable * field);

        virtual ktl::StatusCode ReadPointer(IFabricSerializable ** field, /* [in] */ FabricActivatorFunction activator);

        virtual ktl::StatusCode WritePointerArray(/* [in][size_is(count)] */ IFabricSerializable ** field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadPointerArray(/* [out][size_is(count)] */ IFabricSerializable ** field, /* [in] */ FabricActivatorFunction activator, /* [in][out] */ std::uint32_t & count);
    
        virtual ktl::StatusCode WriteString(/* [in] */ opensf::utf16::code_unit * field, /* [in] */ std::uint32_t count);

        virtual ktl::StatusCode ReadString(/* [out][optional][size_is(count)] */ opensf::utf16::code_unit * field, /* [in][out] */ std::uint32_t & count);

        //virtual NTSTATUS WriteStringArray(__in WCHAR * field, __in ULONG count);

        //virtual NTSTATUS ReadStringArray(__out WCHAR * field, __inout ULONG & count);

        virtual ktl::StatusCode WriteByteArrayNoCopy(/* [in] */ FabricIOBuffer const * buffers, /* [in] */ std::uint32_t count, /* [in] */ std::uint32_t flags);

        virtual ktl::StatusCode ReadByteArrayNoCopy(/* [in][out][size_is(count)] */ FabricIOBuffer * bytes, /* [in][out] */ std::uint32_t & count);


        virtual ktl::StatusCode SeekToBegin();

        virtual ktl::StatusCode SeekToEnd();

        ktl::StatusCode Seek(std::uint32_t offset) override;
        std::uint32_t Position() const override;

        ktl::StatusCode GetNextBuffer(/* [out] */ FabricIOBuffer & buffer, /* [out] */ bool & isExtensionData) override;

        ktl::StatusCode GetAllBuffers(/* [out] */ FabricIOBuffer* bufferArray, /* [in][out] */ size_t & count) const override;

        virtual ktl::StatusCode InvokeCallbacks();

        ~FabricSerializableStream();

    private:

        FabricSerializableStream();

        FabricSerializableStream(IFabricStreamUPtr && stream);

        ktl::StatusCode WriteUInt32WithNoMetaData(/* [in] */ std::uint32_t value);

        ktl::StatusCode ReadUInt32WithNoMetaData(/* [out] */ std::uint32_t & value);

        ktl::StatusCode WriteMetadata(/* [in] */ FabricSerializationTypes::Enum value);

        ktl::StatusCode ReadMetadata(/* [out] */ FabricSerializationTypes::Enum & value);

        ktl::StatusCode SeekToLastMetadataPosition();

        ktl::StatusCode SkipCompressedValue(/* [in] */ std::uint32_t maxedSkippedBytes);

        ktl::StatusCode ReadUnknownData();

        ktl::StatusCode ReadUnknownDataSingleValue(FabricSerializationTypes::Enum readMetadata);

        ktl::StatusCode ReadUnknownDataArray(FabricSerializationTypes::Enum readMetadata);

        ktl::StatusCode WriteUnknownDataInExtraScopes();

        ktl::StatusCode ReadSerializableArrayInternal(/* [in][optional][size_is(count)] */ IFabricSerializable ** field, /* [in][out] */ std::uint32_t & count, bool noRead = false);

        ktl::StatusCode ReadPointerArrayInternal(/* [in][out][size_is(count)] */ IFabricSerializable ** field, /* [in] */ FabricActivatorFunction activator, /* [in][out] */ std::uint32_t & count, bool noRead = false);

        ktl::StatusCode ReadUnknownObject();

        template <class T, FabricSerializationTypes::Enum ST>
        ktl::StatusCode WriteBlittableValue(/* [in] */ T field);

        template <class T, FabricSerializationTypes::Enum ST>
        ktl::StatusCode ReadBlittableValue(T & field);

        template <class T, FabricSerializationTypes::Enum ST>
        ktl::StatusCode WriteBlittableArray(/* [in] */ T * field, /* [in] */ std::uint32_t count);

        template <class T, FabricSerializationTypes::Enum ST>
        ktl::StatusCode ReadBlittableArray(/* [out][optional][size_is(count)] */ T * field, /* [in] */ std::uint32_t & count, bool noRead = false);

        template <class T, FabricSerializationTypes::Enum ST, class Compressor>
        ktl::StatusCode WriteCompressableValue(/* [in] */ T field);

        template <class T, FabricSerializationTypes::Enum ST, class Compressor>
        ktl::StatusCode ReadCompressableValue(T & field);

        template <class T, FabricSerializationTypes::Enum ST, class Compressor>
        ktl::StatusCode WriteCompressableArray(/* [in][size_is(count)] */ T * field, /* [in] */ std::uint32_t count);

        template <class T, FabricSerializationTypes::Enum ST, class Compressor>
        ktl::StatusCode ReadCompressableArray(/* [out][optional][size_is(count)] */ T * field, /* [in][out] */ std::uint32_t & count, bool noRead = false);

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

        ktl::StatusCode ReadSerializableInternal(/* [in] */ IFabricSerializable * object, /* [in] */ ObjectContext context);

        ktl::StatusCode PushObject(/* [in] */ IFabricSerializable * object);

        ktl::StatusCode PopObject(/* [out] */ IFabricSerializable ** object);

        ktl::StatusCode CurrentObjectContext(/* [out] */ ObjectContext ** context);

        IFabricStreamUPtr _stream;
        std::uint32_t _lastMetadataPosition;
        std::vector<ObjectContext> _objectStack;
        volatile std::int32_t _noCopyIndex;
        std::atomic<std::int32_t> _RefCount;
    };
}
