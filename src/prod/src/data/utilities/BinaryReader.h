// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <bit>
#include <limits>
#include <string>

namespace Data
{
    namespace Utilities
    {

#define NULL_KBUFFER_SERIALIZATION_CODE -1
#define BINARYREADER_TAG 'RniB'

        //
        // A Binary Reader abstraction for reading objects from a memory stream
        // Current implementation uses a KInChannel to read the data from a memory channel
        //
        class BinaryReader : public KObject<BinaryReader>
        {
        public:

            //
            // TODO: Remove Copy
            // The readbuffer is copied into the binary reader's underlying memory buffer
            //
            BinaryReader(
                /* [in] */ KBuffer const & readBuffer,
                /* [in] */ KAllocator & allocator);

            //
            // Gets/Sets the underlying cursor
            //
            __declspec(property(get = get_Position, put = set_Position)) std::uint32_t Position;
            std::uint32_t get_Position() const
            {
                return memChannel_.GetCursor();
            }

            void set_Position(std::uint32_t value)
            {
                ktl::StatusCode status = memChannel_.SetCursor(value, KMemChannel::eFromBegin);
                THROW_ON_FAILURE(status);
            }

            __declspec(property(get = get_Length)) std::uint32_t Length;
            std::uint32_t get_Length() const
            {
                return memChannel_.Size();
            }

#pragma region POD BASED TYPES
            void Read(/* [out] */ bool & value)
            {
                ktl::StatusCode status = memChannel_.Read(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }

            void Read(/* [out] */ std::uint8_t & value)
            {
                ktl::StatusCode status = memChannel_.Read(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }

            void Read(/* [out] */ std::uint32_t & value)
            {
                ktl::StatusCode status = memChannel_.Read(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }

            void Read(/* [out] */ std::int32_t & value)
            {
                ktl::StatusCode status = memChannel_.Read(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }

            void Read(/* [out] */ std::uint64_t & value)
            {
                ktl::StatusCode status = memChannel_.Read(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }

            void Read(/* [out] */ std::int64_t & value)
            {
                ktl::StatusCode status = memChannel_.Read(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }

            void Read(/* [out] */ KGuid & value)
            {
                ktl::StatusCode status = memChannel_.Read(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }
            ktl::StatusCode ReadByBytes(/* [out] */ std::int32_t& value) noexcept { return ReadLittleEndian(value); }
            ktl::StatusCode ReadByBytes(/* [out] */ std::int64_t& value) noexcept { return ReadLittleEndian(value); }
#pragma endregion

#pragma region STRING TYPES
            void Read(/* [out] */ std::wstring & value);

            void Read(
                /* [out] */ KString::SPtr & value,
                /* [in][optional] */ Encoding encoding = Encoding::UTF8)
            {
                ktl::StatusCode status = STATUS_UNSUCCESSFUL;

                if (encoding == Encoding::UTF8)
                {
                    // This operation does two copies.
                    std::wstring utf16string;
                    Read(utf16string);

                    // Copy 3: Converting the buffer with string (null terminated char*)
                    status = KString::Create(value, allocator_, utf16string.c_str());
                    THROW_ON_FAILURE(status);
                    ASSERT_IFNOT(value->IsNullTerminated(), "BinaryReader: Read value is not null terminated");
                    return;
                }
                ReadText<opensf::utf16::code_unit, KString>(value);
            }

            void Read(/* [out] */ KUri::SPtr & value)
            {
                ktl::StatusCode status = STATUS_UNSUCCESSFUL;

                // This operation does two copies.
                std::wstring utf16string;
                Read(utf16string);

                // Copy 3: Converting the buffer with KUri (null terminated char*)
                status = KUri::Create(utf16string.c_str(), allocator_, value);
                THROW_ON_FAILURE(status);
            }

            void Read(/* [out] */ KStringA::SPtr & value)
            {
                ReadText<char, KStringA>(value);
            }
#pragma endregion

#pragma region BUFFER TYPES
            void Read(/* [out] */ KBuffer::SPtr & value);

            void Read(
                /* [in] */ std::uint32_t sizeToRead,
                /* [out] */ KBuffer::SPtr & value)
            {
                ASSERT_IFNOT(sizeToRead > 0, "Invalid read size: {0} in binary reader", sizeToRead);

                ktl::StatusCode status = memChannel_.Read(sizeToRead, value->GetBuffer());
                THROW_ON_FAILURE(status);
            }
#pragma endregion

        private:

            BinaryReader();

            template<class T>
            ktl::StatusCode ReadLittleEndian(T& value) noexcept
            {
                T encoded;
                auto status = memChannel_.Read(sizeof(encoded), &encoded);
                if (!ktl::status::succeeded(status)) { return status; }
                if constexpr (std::endian::native == std::endian::big) { encoded = std::byteswap(encoded); }
                value = encoded;
                return ktl::status::success;
            }

            std::uint32_t ReadStringLength(std::uint32_t bytesPerCharacter);

            template<class Char, class String>
            void ReadText(typename String::SPtr& value)
            {
                auto length = ReadStringLength(sizeof(Char));
                if (length >= String::MaxLength) { throw ktl::Exception(STATUS_INTEGER_OVERFLOW); }
                typename String::SPtr result;
                auto status = String::Create(result, allocator_, length + 1);
                THROW_ON_FAILURE(status);
                auto buffer = static_cast<Char*>(*result);
                if (length)
                {
                    status = memChannel_.Read(length * sizeof(Char), buffer);
                    THROW_ON_FAILURE(status);
                }
                buffer[length] = 0;
                result->MeasureThis();
                value = std::move(result);
            }

            KMemChannel memChannel_;
            KAllocator & allocator_;
        };
    }
}
