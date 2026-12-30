// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TStoreTests
{
   class TestTransactionContext
   {
   public:
      TestTransactionContext();

      TestTransactionContext(
         /* [in] */ std::int64_t seqeunceNumber,
         /* [in][optional] */ Data::Utilities::OperationData const * const metadata,
         /* [in][optional] */ Data::Utilities::OperationData const * const undo,
         /* [in][optional] */ Data::Utilities::OperationData const * const redo,
         /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext,
         /* [in][optional] */ std::int64_t stateProviderId);

      ~TestTransactionContext();

      __declspec(property(get = get_SequenceNumber)) std::int64_t SequenceNumber;
      std::int64_t get_SequenceNumber() const
      {
         return sequenceNumber_;
      }

      __declspec(property(get = get_Metadata)) Data::Utilities::OperationData::CSPtr MetaData;
      Data::Utilities::OperationData::CSPtr get_Metadata() const
      {
         return metaData_;
      }

      __declspec(property(get = get_Undo)) Data::Utilities::OperationData::CSPtr Undo;
      Data::Utilities::OperationData::CSPtr get_Undo() const
      {
         return undo_;
      }

      __declspec(property(get = get_Redo)) Data::Utilities::OperationData::CSPtr Redo;
      Data::Utilities::OperationData::CSPtr get_Redo() const
      {
         return redo_;
      }

      __declspec(property(get = get_OperationContext, put = put_OperationContext)) TxnReplicator::OperationContext::CSPtr Context;
      TxnReplicator::OperationContext::CSPtr get_OperationContext() const
      {
         return operationContext_;
      }

      void put_OperationContext(/* [in] */ TxnReplicator::OperationContext::CSPtr value)
      {
         operationContext_ = value;
      }

      __declspec(property(get = get_StateproviderId)) std::int64_t StateproviderId;
      std::int64_t get_StateproviderId() const
      {
         return stateproviderId_;
      }

   private:
      std::int64_t sequenceNumber_ = INT64_MIN;
      Data::Utilities::OperationData::CSPtr metaData_;
      Data::Utilities::OperationData::CSPtr undo_;
      Data::Utilities::OperationData::CSPtr redo_;
      TxnReplicator::OperationContext::CSPtr operationContext_;
      std::int64_t stateproviderId_;
   };
}
