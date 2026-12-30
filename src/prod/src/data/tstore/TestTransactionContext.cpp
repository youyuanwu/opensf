// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "StoreTestTypes.h"

import std;
import opensf.common.tracing;

using namespace Data::Utilities;
using namespace TStoreTests;

TestTransactionContext::TestTransactionContext()
{
}

TestTransactionContext::~TestTransactionContext()
{
}

TestTransactionContext::TestTransactionContext(
    /* [in] */ std::int64_t seqeunceNumber,
    /* [in][optional] */ Data::Utilities::OperationData const * const metadata,
    /* [in][optional] */ Data::Utilities::OperationData const * const undo,
    /* [in][optional] */ Data::Utilities::OperationData const * const redo,
    /* [in][optional] */ TxnReplicator::OperationContext const * const operationContext,
    /* [in][optional] */ std::int64_t stateProviderId)
    :metaData_(metadata),
    sequenceNumber_(seqeunceNumber),
    undo_(undo),
    redo_(redo),
    operationContext_(operationContext),
    stateproviderId_(stateProviderId)
{

}

