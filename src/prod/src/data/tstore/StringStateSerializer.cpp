// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "VersionTypes.h"
#include "StringStateSerializer.h"

import std;
import opensf.common.tracing;
using namespace Data::TStore;

        StringStateSerializer::StringStateSerializer(Data::Utilities::Encoding encoding) : encoding_(encoding)
        {
        }

        StringStateSerializer::~StringStateSerializer()
        {
        }

        ktl::StatusCode StringStateSerializer::Create(
            /* [in] */ KAllocator & allocator,
            /* [out] */ StringStateSerializer::SPtr & result,
            /* [in][optional] */ Data::Utilities::Encoding encoding)
        {
            result = _new(STRING_SERIALIZER_TAG, allocator) StringStateSerializer(encoding);

            if (!result)
            {
                return STATUS_INSUFFICIENT_RESOURCES;
            }

            return STATUS_SUCCESS;
        }

        void StringStateSerializer::Write(
            /* [in] */ KString::SPtr value,
            /* [in] */ BinaryWriter& binaryWriter)
        {
            binaryWriter.Write(*value, encoding_);
        }

        KString::SPtr StringStateSerializer::Read(/* [in] */ BinaryReader& binaryReader)
        {
            KString::SPtr value;
            binaryReader.Read(value, encoding_);
            return value;
        }
