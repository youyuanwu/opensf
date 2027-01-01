// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Serialization.h"
#include <cassert>
#include <concepts>

class KWString;
template<class T> struct ArrayUtility;

namespace Serialization
{
    //template <>
    //struct ArrayUtility<ULONG>
    //{
    //    static NTSTATUS WriteArray(__in IFabricSerializableStream * stream, __in ULONG * data, __in ULONG count)
    //    {
    //        return stream->WriteUInt32Array(data, count);
    //    }
    //
    //    static NTSTATUS ReadArray(__in IFabricSerializableStream * stream, __out ULONG * data, __inout ULONG & count)
    //    {
    //        return stream->ReadUInt32Array(data, count);
    //    }
    //};

    template <class T>
    IFabricSerializable * DefaultActivator(FabricTypeInformation)
    {
        return new (WF_SERIALIZATION_TAG, FabricSerializationCommon::GetNonPagedKtlAllocator()) T();
    }

    struct KSerializationHelper
    {
        KSerializationHelper(KSerializationHelper const &);
        KSerializationHelper & operator=(KSerializationHelper const &);

    public:
        KSerializationHelper(IFabricSerializableStream * stream)
            : stream_(stream)
        {
        }

        template<class T>
        ktl::StatusCode Write(T & object)
        {
            __if_exists(T::GetTypeInformation)
            {
                return this->stream_->WriteSerializable(&object);
            }
            __if_not_exists(T::GetTypeInformation)
            {
                static_assert(false, "This is a T");
            }
        }

        template<class T>
        ktl::StatusCode Read(T & object)
        {
            __if_exists(T::GetTypeInformation)
            {
                return this->stream_->ReadSerializable(&object);
            }
            __if_not_exists(T::GetTypeInformation)
            {
                static_assert(false, "This is a T");
            }
        }

        ktl::StatusCode Write(IFabricSerializable * object)
        {
            return this->stream_->WritePointer(object);
        }

        ktl::StatusCode Read(/* [out] */ IFabricSerializable ** object, /* [in] */ FabricActivatorFunction activator)
        {
            return this->stream_->ReadPointer(object, activator);
        }

        template <class T>
        ktl::StatusCode Write(KUniquePtr<T> & object)
        {
            return this->stream_->WritePointer(object.get());
        }

        template <class T>
        ktl::StatusCode Read(KUniquePtr<T> & object, /* [in] */ FabricActivatorFunction activator = nullptr)
        {
            IFabricSerializable * pointer = nullptr;

            if (activator == nullptr)
            {
                activator = DefaultActivator<T>;
            }

            ktl::StatusCode status = this->stream_->ReadPointer(&pointer, activator);

            KUniquePtr<T> decoded(static_cast<T*>(pointer));
            if (status == ktl::status::success) { object = std::move(decoded); }

            return status;
        }

        ktl::StatusCode Write(IFabricSerializable & object)
        {
            return this->stream_->WriteSerializable(&object);
        }

        ktl::StatusCode Read(IFabricSerializable & object)
        {
            return this->stream_->ReadSerializable(&object);
        }

        // Only Full callers that serialize KWString need its definition.
        template <std::same_as<KWString> T>
        ktl::StatusCode Write(T & field)
        { 
            auto& text = static_cast<opensf::utf16::counted_string&>(field);
            return this->stream_->WriteString(text.Buffer, text.Length / sizeof(wchar_t));
        }

        template <std::same_as<KWString> T>
        ktl::StatusCode Read(T & field)
        {
            field = T();

            std::uint32_t size = 0;
            std::unique_ptr<opensf::utf16::code_unit[]> buffer;

            ktl::StatusCode status = this->stream_->ReadString(nullptr, size);

            if (K_STATUS_BUFFER_TOO_SMALL == status)
            {
                // Preserve the HRESULT returned by this overload, not STATUS_INTEGER_OVERFLOW.
                constexpr auto arithmeticOverflow = static_cast<ktl::StatusCode>(0x80070216u);
                if (size == UINT32_MAX) return arithmeticOverflow;

                buffer.reset(new (std::nothrow) opensf::utf16::code_unit[size + 1]);

                if (buffer == nullptr)
                {
                    return ktl::status::insufficient_resources;
                }
            }
            else if (ktl::status::succeeded(status))
            {
                return ktl::status::success;
            }
            else
            {
                return status;
            }

            status = this->stream_->ReadString(buffer.get(), size);

            if (ktl::status::succeeded(status))
            {
                buffer[size] = L'\0';
            }
            else
            {
                return status;
            }

            field = std::wstring_view(buffer.get(), size);

            if (ktl::status::is_error(field.Status()))
            {
                return field.Status();
            }

            return ktl::status::success;
        }

        template <class T>
        ktl::StatusCode Write(KArray<KUniquePtr<T>> & field)
        {
            if (field.IsEmpty()) { return stream_->WritePointerArray(nullptr, 0); }
            std::unique_ptr<IFabricSerializable*[]> pointers(new (std::nothrow) IFabricSerializable*[field.Count()]);
            if (!pointers) { return ktl::status::insufficient_resources; }
            for (std::uint32_t i = 0; i < field.Count(); ++i) { pointers[i] = field[i].get(); }
            return stream_->WritePointerArray(pointers.get(), field.Count());
        }

        template <class T>
        ktl::StatusCode Read(KArray<KUniquePtr<T>> & field, /* [in] */ FabricActivatorFunction activator = nullptr)
        {
            if (activator == nullptr)
            {
                activator = DefaultActivator<T>;
            }

            std::uint32_t size = 0;
            auto status = stream_->ReadPointerArray(nullptr, activator, size);
            if (status == ktl::status::success) { field.Clear(); }
            if (status != K_STATUS_BUFFER_TOO_SMALL) { return status; }

            KArray<KUniquePtr<T>> decoded(size, size, 50);
            if (!ktl::status::succeeded(decoded.Status())) { return decoded.Status(); }
            std::unique_ptr<IFabricSerializable*[]> pointers(new (std::nothrow) IFabricSerializable*[size]{});
            if (!pointers) { return ktl::status::insufficient_resources; }
            status = stream_->ReadPointerArray(pointers.get(), activator, size);
            // The stream transfers each activated object even if a later read fails.
            for (std::uint32_t i = 0; i < decoded.Count(); ++i) { decoded[i].reset(static_cast<T*>(pointers[i])); }
            if (status == ktl::status::success) { field = std::move(decoded); }
            return status;
        }

        template <class T>
        ktl::StatusCode Write(KArray<T> & field)
        {
            return ArrayUtility<T>::WriteArray(this->stream_, field.Data(), field.Count());
        }

        template <class T>
        ktl::StatusCode Read(KArray<T> & field)
        {
            std::uint32_t size = field.Max();
            ktl::StatusCode status = ArrayUtility<T>::ReadArray(this->stream_, field.Data(), size);

            if (K_STATUS_BUFFER_TOO_SMALL == status)
            {
                field = KArray<T>(size, size, 50);
                status = field.Status();

                if (ktl::status::is_error(status))
                {
                    return status;
                }
            }
            else if (ktl::status::succeeded(status))
            {
                bool setCount = field.SetCount(size);
                assert(setCount);

                return ktl::status::success;
            }
            else
            {
                return status;
            }

            size = field.Max();

            status = ArrayUtility<T>::ReadArray(this->stream_, field.Data(), size);

            if (ktl::status::is_error(status))
            {
                return status;
            }

            return status;
        }

        ktl::StatusCode WriteStartType() { return this->stream_->WriteStartType(); };

        ktl::StatusCode WriteEndType(FabricCompletionCallback callback = nullptr, void * state = nullptr) { return this->stream_->WriteEndType(callback, state); };

        ktl::StatusCode Write(bool field) { return this->stream_->WriteBool(field); };

        ktl::StatusCode Write(char field) { return this->stream_->WriteChar(field); };

        ktl::StatusCode Write(std::uint8_t field) { return this->stream_->WriteUChar(field); };

        ktl::StatusCode Write(std::int16_t field) { return this->stream_->WriteShort(field); };

        ktl::StatusCode Write(std::uint16_t field) { return this->stream_->WriteUShort(field); };

        ktl::StatusCode Write(std::int32_t field) { return this->stream_->WriteInt32(field); };

        ktl::StatusCode Write(std::uint32_t field) { return this->stream_->WriteUInt32(field); };

        ktl::StatusCode Write(std::int64_t field) { return this->stream_->WriteInt64(field); };

        ktl::StatusCode Write(std::uint64_t field) { return this->stream_->WriteUInt64(field); };

        ktl::StatusCode Write(opensf::guid field) { return this->stream_->WriteGuid(field); };

        ktl::StatusCode Write(KGuid field) { return this->stream_->WriteGuid(field); };

        ktl::StatusCode Write(double field) { return this->stream_->WriteDouble(field); };

        ktl::StatusCode ReadStartType() { return this->stream_->ReadStartType(); };

        ktl::StatusCode ReadEndType() { return this->stream_->ReadEndType(); };

        ktl::StatusCode Read(bool & field) { return this->stream_->ReadBool(field); };

        ktl::StatusCode Read(char & field) { return this->stream_->ReadChar(field); };

        ktl::StatusCode Read(std::uint8_t & field) { return this->stream_->ReadUChar(field); };

        ktl::StatusCode Read(std::int16_t & field) { return this->stream_->ReadShort(field); };

        ktl::StatusCode Read(std::uint16_t & field) { return this->stream_->ReadUShort(field); };

        ktl::StatusCode Read(std::int32_t & field) { return this->stream_->ReadInt32(field); };

        ktl::StatusCode Read(std::uint32_t & field) { return this->stream_->ReadUInt32(field); };

        ktl::StatusCode Read(std::int64_t & field) { return this->stream_->ReadInt64(field); };

        ktl::StatusCode Read(std::uint64_t & field) { return this->stream_->ReadUInt64(field); };

        ktl::StatusCode Read(opensf::guid & field) { return this->stream_->ReadGuid(field); };

        ktl::StatusCode Read(KGuid & field) { return this->stream_->ReadGuid(field); };

        ktl::StatusCode Read(double & field) { return this->stream_->ReadDouble(field); };

    private:

        //template <class T>
        //static ActivatorFunction GetActivatorFunction()
        //{
        //    __if_exists(T::Create)
        //    {
        //        return T::Create;
        //    }

        //    __if_not_exists(T::Create)
        //    {
        //        return ActivatorHelper<T>::Create;
        //    }
        //}

        IFabricSerializableStream * stream_;
    };


    // Below code was generated by a tool

    #define CheckStatus(statusValue)         \
        if (ktl::status::is_error(statusValue))           \
        {                               \
            return statusValue;              \
        }                               \


    #define K_FIELDS_01(ARG0) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_02(ARG0, ARG1) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_03(ARG0, ARG1, ARG2) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_04(ARG0, ARG1, ARG2, ARG3) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_05(ARG0, ARG1, ARG2, ARG3, ARG4) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_06(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_07(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_08(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_09(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_10(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_11(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_12(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_13(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG12);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG12);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_14(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG12);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG13);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG12);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG13);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_15(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG12);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG13);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG14);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG12);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG13);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG14);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_16(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG12);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG13);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG14);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG15);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG12);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG13);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG14);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG15);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_17(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG12);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG13);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG14);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG15);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG16);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG12);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG13);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG14);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG15);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG16);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_18(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG12);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG13);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG14);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG15);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG16);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG17);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG12);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG13);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG14);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG15);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG16);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG17);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_19(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG12);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG13);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG14);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG15);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG16);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG17);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG18);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG12);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG13);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG14);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG15);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG16);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG17);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG18);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_20(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG12);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG13);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG14);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG15);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG16);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG17);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG18);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG19);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG12);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG13);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG14);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG15);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG16);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG17);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG18);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG19);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_21(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG12);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG13);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG14);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG15);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG16);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG17);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG18);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG19);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG20);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG12);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG13);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG14);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG15);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG16);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG17);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG18);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG19);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG20);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_22(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG12);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG13);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG14);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG15);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG16);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG17);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG18);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG19);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG20);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG21);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG12);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG13);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG14);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG15);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG16);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG17);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG18);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG19);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG20);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG21);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_23(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21, ARG22) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG12);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG13);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG14);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG15);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG16);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG17);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG18);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG19);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG20);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG21);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG22);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG12);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG13);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG14);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG15);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG16);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG17);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG18);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG19);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG20);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG21);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG22);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_24(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21, ARG22, ARG23) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG12);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG13);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG14);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG15);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG16);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG17);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG18);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG19);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG20);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG21);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG22);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG23);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG12);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG13);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG14);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG15);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG16);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG17);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG18);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG19);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG20);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG21);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG22);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG23);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \


    #define K_FIELDS_25(ARG0, ARG1, ARG2, ARG3, ARG4, ARG5, ARG6, ARG7, ARG8, ARG9, ARG10, ARG11, ARG12, ARG13, ARG14, ARG15, ARG16, ARG17, ARG18, ARG19, ARG20, ARG21, ARG22, ARG23, ARG24) \
        virtual ktl::StatusCode Write(IFabricSerializableStream * stream)       \
        {                                                           \
            ktl::StatusCode status = __super::Write(stream);        \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.WriteStartType();                 \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG0);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG1);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG2);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG3);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG4);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG5);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG6);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG7);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG8);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG9);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG10);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG11);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG12);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG13);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG14);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG15);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG16);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG17);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG18);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG19);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG20);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG21);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG22);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG23);                      \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Write(ARG24);                      \
            CheckStatus(status);                                    \
                                                                    \
            return streamHelper.WriteEndType();                     \
        }                                                           \
                                                                    \
        virtual ktl::StatusCode Read(IFabricSerializableStream * stream) \
        {                                                           \
            ktl::StatusCode status = __super::Read(stream);         \
            CheckStatus(status);                                    \
                                                                    \
            KSerializationHelper streamHelper(stream);              \
                                                                    \
            status = streamHelper.ReadStartType();                  \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG0);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG1);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG2);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG3);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG4);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG5);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG6);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG7);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG8);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG9);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG10);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG11);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG12);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG13);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG14);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG15);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG16);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG17);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG18);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG19);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG20);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG21);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG22);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG23);                       \
            CheckStatus(status);                                    \
                                                                    \
            status = streamHelper.Read(ARG24);                       \
            CheckStatus(status);                                    \
                                                                    \
            return stream->ReadEndType();                           \
        }                                                           \

}

