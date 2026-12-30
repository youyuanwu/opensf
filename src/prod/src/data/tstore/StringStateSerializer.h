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
                /* [in] */ KAllocator & allocator,
                /* [out] */ StringStateSerializer::SPtr & result,
                /* [in][optional] */ Data::Utilities::Encoding encoding = Data::Utilities::UTF8);

            void Write(
                /* [in] */ KString::SPtr value,
                /* [in] */ Data::Utilities::BinaryWriter& binaryWriter);

            KString::SPtr Read(/* [in] */ Data::Utilities::BinaryReader& binaryReader);
        private:
            StringStateSerializer(/* [in] */ Data::Utilities::Encoding encoding);
            
            Data::Utilities::Encoding encoding_;
        };
    }
}
