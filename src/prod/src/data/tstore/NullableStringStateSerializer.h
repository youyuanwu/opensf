// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define NULLABLE_STRING_SERIALIZER_TAG 'tsSN'

namespace Data
{
    namespace TStore
    {
        class NullableStringStateSerializer :
            public KObject<NullableStringStateSerializer>
            , public KShared<NullableStringStateSerializer>
            , public Data::StateManager::IStateSerializer<KString::SPtr>
        {
            K_FORCE_SHARED(NullableStringStateSerializer)
            K_SHARED_INTERFACE_IMP(IStateSerializer)
        public:
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [out] */ NullableStringStateSerializer::SPtr & result,
                /* [in][optional] */ Data::Utilities::Encoding encoding = Data::Utilities::UTF8);

            void Write(
                /* [in] */ KString::SPtr value,
                /* [in] */ Data::Utilities::BinaryWriter& binaryWriter);

            KString::SPtr Read(/* [in] */ Data::Utilities::BinaryReader& binaryReader);
        private:
            NullableStringStateSerializer(/* [in] */ Data::Utilities::Encoding encoding);
            
            Data::Utilities::Encoding encoding_;
        };
    }
}
