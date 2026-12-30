// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace TStore
    {
        class FilePropertySection : public KObject<FilePropertySection>, public KShared<FilePropertySection>
        {
            K_FORCE_SHARED_WITH_INHERITANCE(FilePropertySection);

        public:
            virtual void Write(/* [in] */ BinaryWriter&);

            template<typename TProperties>
            static KSharedPtr<TProperties> Read(
                /* [in] */ BinaryReader& reader,
                /* [in] */ BlockHandle const & handle,
                /* [in] */ KAllocator& allocator)
            {
                KSharedPtr<TProperties> properties;
                ktl::StatusCode status = TProperties::Create(allocator, properties);
                Diagnostics::Validate(status);
                if (handle.Offset < 0)
                {
                    throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //todo: Pick the right status for InvalidDataException(SR.Error_FilePropertySection_Missing);
                }

                if (handle.Size == 0)
                {
                    return properties;
                }

                // The FileProperties start at the given 'offset' within the stream, and contains properties up to 'offset' + 'size'.
                reader.Position = static_cast<std::uint32_t>(handle.Offset);

                while (reader.Position < static_cast<std::uint32_t>(handle.EndOffset()))
                {
                    // Read the property name.
                    std::uint32_t property = 0;
                    reader.Read(property);

                    // Read the size in bytes of the property's value.
                    std::uint32_t valueSize = VarInt::ReadInt32(reader);
                    if (valueSize < 0)
                    {
                        throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //todo: Pick the right status for InvalidDataException(string.Format(CultureInfo.CurrentCulture, SR.Error_FilePropertySection_CorruptSizeNegative_OneArgs, valueSize));
                    }

                    if (reader.Position + valueSize > handle.EndOffset())
                    {
                        throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //todo: Pick the right status for InvalidDataException(SR.Error_FilePropertySection_CorruptSizeExtend);
                    }

                    // Read the property's value.
                    properties->ReadProperty(reader, property, valueSize);
                }

                // Validate the properties section ended exactly where expected.
                if (reader.Position != static_cast<std::uint32_t>(handle.EndOffset()))
                {
                    throw ktl::Exception(K_STATUS_OBJECT_NOT_ATTACHED); //todo: InvalidDataException(SR.Error_FilePropertySection_CorruptSizeIncorrect);
                }

                return properties;
            }
            
        protected:
            virtual void ReadProperty(
                /* [in] */ BinaryReader& reader,
                /* [in] */ std::uint32_t property,
                /* [in] */ std::uint32_t valueSize);
        };
    }
}
