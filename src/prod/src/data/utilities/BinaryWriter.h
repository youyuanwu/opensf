// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <bit>

namespace Data
{
    namespace Utilities
    {
        //
        // A Binary Writer abstraction for writing objects into a memory stream
        // Current implementation uses a KOutChannel to write the data into a memory channel
        //
        class BinaryWriter 
            : public KObject<BinaryWriter>
        {

        public:

            BinaryWriter(/* [in] */ KAllocator & allocator);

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
                std::uint32_t size = memChannel_.Size();

                if (size < value)
                {
                    // Calculate the difference between the current memChannel size and our target position
                    std::uint32_t diff = value - size;
                    char dummy = '\0';
                    ktl::StatusCode status = STATUS_SUCCESS;

                    // #11444928: Throwing coding error - BinaryWriter : set_Position memchannel cursor 95 is not equal to value 96
                    // Ensure the cursor position is equal to the last valid position in the memChannel
                    // This is necessary to ensure the below padding results in memChannel cursor == value 
                    // Otherwise, final cursor position might not be equal to target position despite padding

                    status = memChannel_.SetCursor(size, KMemChannel::eFromBegin);

                    ASSERT_IFNOT(
                        ktl::status::succeeded(status),
                        "BinaryWriter:set_Position: KMemChannel failed to set cursor. Actual: {0}. Target:{1}",
                        memChannel_.GetCursor(),
                        value);

                    while (diff > 0)
                    {
                        status = memChannel_.Write(sizeof(dummy), &dummy);

                        ASSERT_IFNOT(
                            ktl::status::succeeded(status),
                            "BinaryWriter:set_Position: KMemChannel failed to write. Actual: {0}. Target:{1}. Current diff:{2}",
                            memChannel_.GetCursor(),
                            value,
                            diff);

                        diff--;
                    }
                }
                else
                {
                    ktl::StatusCode status = memChannel_.SetCursor(value, KMemChannel::eFromBegin);
                    ASSERT_IFNOT(
                        ktl::status::succeeded(status),
                        "BinaryWriter:set_Position: KMemChannel failed to set cursor. Actual: {0}. Target:{1}",
                        memChannel_.GetCursor(),
                        value);
                }

                ASSERT_IFNOT(
                    memChannel_.GetCursor() == value,
                    "BinaryWriter:set_Position: KMemChannel cursor {0} is not equal to value {1}",
                    memChannel_.GetCursor(),
                    value);
            }

            //
            // Gets the size of the underlying KMemChannel. 
            // TEST ONLY
            //
            __declspec(property(get = get_TestSize)) std::uint32_t Test_Size;
            std::uint32_t get_TestSize() const
            {
                return memChannel_.Size();
            }

            //
            //  Releases the underlying memory and brings it back to the original state when just constructed
            //
            void Reset();

#pragma region POD BASED TYPES
            void Write(/* [in] */ bool value)
            {
                ktl::StatusCode status = memChannel_.Write(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }

            void Write(/* [in] */ std::uint8_t value)
            {
                ktl::StatusCode status = memChannel_.Write(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }

            void Write(/* [in] */ std::uint32_t value)
            {
                ktl::StatusCode status = memChannel_.Write(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }

            void Write(/* [in] */ std::int32_t value)
            {
                ktl::StatusCode status = memChannel_.Write(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }

            void Write(/* [in] */ std::uint64_t value)
            {
                ktl::StatusCode status = memChannel_.Write(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }

            void Write(/* [in] */ std::int64_t value)
            {
                ktl::StatusCode status = memChannel_.Write(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }

            void Write(/* [in] */ KGuid const & value)
            {
                ktl::StatusCode status = memChannel_.Write(sizeof(value), &value);
                THROW_ON_FAILURE(status);
            }
#pragma endregion

#pragma region
            // Note: In managed NamedOperationDataCollection, we used BitConverter::GetBytes to turn int
            // into bytes and serialize it. To make the copy part backwards compatible, we write the same thing.
            ktl::StatusCode WriteInBytes(/* [in] */ std::int32_t value)
            {
                if constexpr (std::endian::native == std::endian::big) { value = std::byteswap(value); }
                return memChannel_.Write(sizeof(value), &value);
            }

            ktl::StatusCode WriteInBytes(/* [in] */ std::int64_t value)
            {
                if constexpr (std::endian::native == std::endian::big) { value = std::byteswap(value); }
                return memChannel_.Write(sizeof(value), &value);
            }
#pragma endregion

#pragma region STRING TYPES
            void Write(
                /* [in] */ KString const & value,
                /* [in][optional] */ Encoding encoding = Encoding::UTF8)
            {
                Write(static_cast<KStringView>(value), encoding);
            }

            void Write(
                /* [in] */ KStringView const & value,
                /* [in][optional] */ Encoding encoding = Encoding::UTF8);

            void Write(/* [in] */ std::string const & value)
            { 
                size_t length = value.length();
                ASSERT_IF(length > UINT32_MAX, "BinaryWriter: Write std::string value is larger than ULONG MAX {0}", length);

                VarInt::Write(*this, static_cast<std::uint32_t>(length));
                ktl::StatusCode status = memChannel_.Write(static_cast<std::uint32_t>(length), value.c_str());
                THROW_ON_FAILURE(status);
            }

            void Write(/* [in] */ KUri const & value)
            {
                Write(value.Get(KUriView::UriFieldType::eRaw));
            }

            void Write(/* [in] */ KStringA const & value)
            {
                ASSERT_IFNOT(value.IsNullTerminated(), "BinaryWriter: Write KStringA value is not null terminated");

                VarInt::Write(*this, static_cast<std::uint32_t>(value.Length()));
                ktl::StatusCode status = memChannel_.Write(static_cast<std::uint32_t>(value.Length()), value);
                THROW_ON_FAILURE(status);
            }

            void Write(/* [in] */ KStringViewA const & value)
            {
                ASSERT_IFNOT(value.IsNullTerminated(), "BinaryWriter: Write KStringViewA value is not null terminated");

                VarInt::Write(*this, static_cast<std::uint32_t>(value.Length()));
                ktl::StatusCode status = memChannel_.Write(static_cast<std::uint32_t>(value.Length()), value);
                THROW_ON_FAILURE(status);
            }
#pragma endregion

#pragma region BUFFER TYPES
            void Write(/* [in][optional] */ KBuffer const * const value);

            void Write(
                /* [in][optional] */ KBuffer const * const value,
                /* [in] */ std::uint32_t length)
            {
                ASSERT_IF(value == nullptr, "BinaryWriter: Write KBuffer is null");
                ASSERT_IF(value->QuerySize() < length, "BinaryWriter: Write KBuffer size {0} is smaller than the length requested {1}", value->QuerySize(), length);

                ktl::StatusCode status = memChannel_.Write(length, value->GetBuffer());
                THROW_ON_FAILURE(status);
            }

            void Write(/* [in] */ KBuffer& value)
            {
                std::uint32_t length = value.QuerySize();
                ktl::StatusCode status = memChannel_.Write(length, value.GetBuffer());
                THROW_ON_FAILURE(status);
            }
#pragma endregion

            // 
            // TODO: Remove COPY
            // Returns a copy of the underlying buffer from the specified start position to the current position
            //
            KBuffer::SPtr GetBuffer(/* [in] */ std::uint32_t startPosition);

            // 
            // TODO: Remove COPY
            // Returns a copy of the underlying buffer from the specified start position
            //
            KBuffer::SPtr GetBuffer(
                /* [in] */ std::uint32_t startPosition,
                /* [in] */ std::uint32_t numberOfBytesToRead);

        private:

            BinaryWriter();

            KMemChannel memChannel_;
            KAllocator & allocator_;
        };
    }
}
