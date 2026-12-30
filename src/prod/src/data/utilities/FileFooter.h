// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Utilities
    {
        class FileFooter : 
            public KObject<FileFooter>, 
            public KShared<FileFooter>
        {
            K_FORCE_SHARED(FileFooter)

        public:
            static ktl::StatusCode Create(
                /* [in] */ BlockHandle & propertiesHandle,
                /* [in] */ std::uint32_t version,
                /* [in] */ KAllocator & allocator,
                /* [out] */ FileFooter::SPtr & result) noexcept;

            static std::uint32_t SerializedSize();

            FileFooter(
                /* [in] */ BlockHandle & propertiesHandle,
                /* [in] */ std::uint32_t version);

            __declspec(property(get = get_Version)) const std::uint32_t Version;
            std::uint32_t get_Version() const { return Version_; }

            __declspec(property(get = get_PropertiesHandle)) BlockHandle::SPtr PropertiesHandle;
            const BlockHandle::SPtr get_PropertiesHandle() const { return PropertiesHandle_; }

            static FileFooter::SPtr Read(
                /* [in] */ BinaryReader & binaryReader,
                /* [in] */ BlockHandle const & handle,
                /* [in] */ KAllocator & allocator);

            void Write(/* [in] */ BinaryWriter & binaryWriter);

        private:
            std::uint32_t Version_;
            BlockHandle::SPtr PropertiesHandle_;
        };
    }
}
