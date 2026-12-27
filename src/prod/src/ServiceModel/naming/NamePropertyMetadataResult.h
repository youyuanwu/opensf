// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/Win32Types.h"

namespace Naming
{
    class NamePropertyMetadataResult : public NamePropertyMetadata
    {
        DEFAULT_COPY_CONSTRUCTOR(NamePropertyMetadataResult)
        DEFAULT_COPY_ASSIGNMENT(NamePropertyMetadataResult)
    
    public:
        NamePropertyMetadataResult();

        NamePropertyMetadataResult(NamePropertyMetadataResult && other);

        NamePropertyMetadataResult(
            Common::NamingUri const & name,
            NamePropertyMetadata && metadata,
            Common::DateTime lastModifiedUtc,
            FABRIC_SEQUENCE_NUMBER sequenceNumber,
            size_t operationIndex);

        __declspec(property(get=get_LastModifiedUtc)) Common::DateTime LastModifiedUtc;
        __declspec(property(get=get_SequenceNumber)) FABRIC_SEQUENCE_NUMBER SequenceNumber;
        __declspec(property(get=get_Name)) Common::NamingUri const & Name;
        __declspec(property(get=get_OperationIndex)) Common::Win32ULong OperationIndex;

        inline Common::DateTime get_LastModifiedUtc() const { return lastModifiedUtc_; }
        inline FABRIC_SEQUENCE_NUMBER get_SequenceNumber() const { return sequenceNumber_; }
        inline Common::NamingUri const & get_Name() const { return name_; }
        inline Common::Win32ULong get_OperationIndex() const { return operationIndex_; }

        void ToPublicApi(Common::ScopedHeap &, FABRIC_NAMED_PROPERTY_METADATA &) const;

        FABRIC_FIELDS_04(lastModifiedUtc_, sequenceNumber_, operationIndex_, name_);

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_CHAIN()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(lastModifiedUtc_)
            DYNAMIC_SIZE_ESTIMATION_MEMBER(name_)
        END_DYNAMIC_SIZE_ESTIMATION()

        BEGIN_JSON_SERIALIZABLE_PROPERTIES()
            SERIALIZABLE_PROPERTY_CHAIN()
            SERIALIZABLE_PROPERTY(ServiceModel::Constants::LastModifiedUtcTimestamp, lastModifiedUtc_)
            SERIALIZABLE_PROPERTY(ServiceModel::Constants::SequenceNumber, sequenceNumber_)
            SERIALIZABLE_PROPERTY(ServiceModel::Constants::Parent, name_)
        END_JSON_SERIALIZABLE_PROPERTIES()
        
    private:
        Common::DateTime lastModifiedUtc_;
        FABRIC_SEQUENCE_NUMBER sequenceNumber_;
        Common::Win32ULong operationIndex_;
        Common::NamingUri name_;
    };
}

DEFINE_USER_ARRAY_UTILITY(Naming::NamePropertyMetadataResult);
