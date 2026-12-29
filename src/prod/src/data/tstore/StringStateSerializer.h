// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define STRING_SERIALIZER_TAG 'moSS'

namespace Data
{
    namespace TStore
    {
        class StringStateSerializer :
            public KObject<StringStateSerializer>
            , public KShared<StringStateSerializer>
            , public Data::StateManager::IStateSerializer<KString::SPtr>
        {
            K_FORCE_SHARED(StringStateSerializer)
            K_SHARED_INTERFACE_IMP(IStateSerializer)
        public:
            static ktl::StatusCode Create(
                KAllocator & allocator,
                StringStateSerializer::SPtr & result,
                Data::Utilities::Encoding encoding = Data::Utilities::UTF8);

            void Write(
                KString::SPtr value,
                Data::Utilities::BinaryWriter& binaryWriter);

            KString::SPtr Read(Data::Utilities::BinaryReader& binaryReader);
        private:
            StringStateSerializer(Data::Utilities::Encoding encoding);
            
            Data::Utilities::Encoding encoding_;
        };
    }
}
