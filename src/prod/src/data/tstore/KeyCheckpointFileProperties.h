// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace TStore
    {
        class KeyCheckpointFileProperties :
            public FilePropertySection
        {
            K_FORCE_SHARED(KeyCheckpointFileProperties)

        public:

            static ktl::StatusCode
                Create(
                    /* [in] */ KAllocator& allocator,
                    /* [out] */ KeyCheckpointFileProperties::SPtr& result);

            __declspec(property(get = get_KeysHandle, put = set_KeysHandle)) BlockHandle::SPtr KeysHandle;
            BlockHandle::SPtr get_KeysHandle() const
            {
                return keysHandleSPtr_;
            }
            void set_KeysHandle(/* [in] */ BlockHandle& value)
            {
                keysHandleSPtr_ = &value;
            }

            __declspec(property(get = get_KeyCount, put = set_KeyCount)) std::uint64_t KeyCount;
            std::uint64_t get_KeyCount() const
            {
                return keyCount_;
            }            
            void set_KeyCount(/* [in] */ std::uint64_t value)
            {
                keyCount_ = value;
            }

            __declspec(property(get = get_FileId, put = set_FileId)) std::uint32_t FileId;
            std::uint32_t get_FileId() const
            {
                return fileId_;
            }
            void set_FileId(/* [in] */ std::uint32_t value)
            {
                fileId_ = value;
            }


            //
            // Serialize KeyCheckpointFileProperties into the given stream.
            // The data is written is 8 bytes aligned.
            // Name            Type        Size
            // 
            // KeyHandle.PID   int         4
            // SerializedSize  VarInt      1
            // RESERVED                    3
            // KeyHandle       bytes       16
            // 
            // KeyCount.PID    int         4
            // SerializedSize  VarInt      1
            // RESERVED                    3
            // KeyCount        long        8
            // 
            // FileId.PID      int         4
            // Size            VarInt      1
            // RESERVED                    3
            // FileId          bytes       4
            // RESERVED                    4
            // 
            void Write(/* [in] */ BinaryWriter& writer) override;

            //
            // Read the given property value.
            //
            void ReadProperty(
                /* [in] */ BinaryReader& reader,
                /* [in] */ std::uint32_t property,
                /* [in] */ std::uint32_t valueSize) override;

        private:

            enum PropertyId : std::int32_t
            {
                KeysHandleProp = 1,
                KeyCountProp = 2,
                FileIdProp = 3,
            };

            std::uint64_t keyCount_;
            std::uint32_t fileId_;
            BlockHandle::SPtr keysHandleSPtr_;

        };
    }
}
