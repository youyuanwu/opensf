// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define RedoUndoOperationData_TAG 'tdUR'

namespace Data
{
    namespace TStore
    {
        class RedoUndoOperationData 
           : public Utilities::OperationData
        {
            K_FORCE_SHARED(RedoUndoOperationData)

        public:
            static ktl::StatusCode Create(
                /* [in] */ KAllocator & allocator,
                /* [in][optional] */ OperationData::SPtr valueOperationData,
                /* [in][optional] */ OperationData::SPtr newValueOperationData,
                /* [out] */ RedoUndoOperationData::SPtr & result);

        public:
            __declspec(property(get = get_ValueOperationData)) OperationData::SPtr ValueOperationData;
            OperationData::SPtr get_ValueOperationData() const
            {
               return valueOperationDataSPtr_;
            }

            __declspec(property(get = get_NewValueOperationData)) OperationData::SPtr NewValueOperationData;
            OperationData::SPtr get_NewValueOperationData() const
            {
               return newValueOperationDataSPtr_;
            }

            static RedoUndoOperationData::SPtr Deserialize(
               /* [in] */ OperationData const & operationData,
               /* [in] */ KAllocator& allocator);

        private:
           void Serialize();

           RedoUndoOperationData(
                /* [in][optional] */ OperationData::SPtr valueOperationData,
                /* [in][optional] */ OperationData::SPtr newValueOperationData);

            static const std::uint32_t SerializedMetadataSize =
                sizeof(std::uint32_t)+
                sizeof(std::uint32_t);

            OperationData::SPtr valueOperationDataSPtr_;
            OperationData::SPtr newValueOperationDataSPtr_;
        };
    }
}

