/*++

    (c) 2012 by Microsoft Corp. All Rights Reserved.

    BaseObjects.cpp

    Description:
      Definitions of base objects

    History:
      AlanWar        05-Nov-2012         Initial version.

--*/

import opensf.ktl.logger;

KtlLogManager::KtlLogManager() = default;
KtlLogManager::~KtlLogManager() = default;
KtlLogManager::AsyncCreateLogContainer::AsyncCreateLogContainer() = default;
KtlLogManager::AsyncCreateLogContainer::~AsyncCreateLogContainer() = default;
KtlLogManager::AsyncOpenLogContainer::AsyncOpenLogContainer() = default;
KtlLogManager::AsyncOpenLogContainer::~AsyncOpenLogContainer() = default;
KtlLogManager::AsyncDeleteLogContainer::AsyncDeleteLogContainer() = default;
KtlLogManager::AsyncDeleteLogContainer::~AsyncDeleteLogContainer() = default;
KtlLogManager::AsyncEnumerateLogContainers::AsyncEnumerateLogContainers() = default;
KtlLogManager::AsyncEnumerateLogContainers::~AsyncEnumerateLogContainers() = default;
KtlLogManager::AsyncConfigureContext::AsyncConfigureContext() = default;
KtlLogManager::AsyncConfigureContext::~AsyncConfigureContext() = default;

KtlLogContainer::KtlLogContainer() = default;
KtlLogContainer::~KtlLogContainer() = default;
KtlLogContainer::AsyncCreateLogStreamContext::AsyncCreateLogStreamContext() = default;
KtlLogContainer::AsyncCreateLogStreamContext::~AsyncCreateLogStreamContext() = default;
KtlLogContainer::AsyncDeleteLogStreamContext::AsyncDeleteLogStreamContext() = default;
KtlLogContainer::AsyncDeleteLogStreamContext::~AsyncDeleteLogStreamContext() = default;
KtlLogContainer::AsyncOpenLogStreamContext::AsyncOpenLogStreamContext() = default;
KtlLogContainer::AsyncOpenLogStreamContext::~AsyncOpenLogStreamContext() = default;
KtlLogContainer::AsyncAssignAliasContext::AsyncAssignAliasContext() = default;
KtlLogContainer::AsyncAssignAliasContext::~AsyncAssignAliasContext() = default;
KtlLogContainer::AsyncRemoveAliasContext::AsyncRemoveAliasContext() = default;
KtlLogContainer::AsyncRemoveAliasContext::~AsyncRemoveAliasContext() = default;
KtlLogContainer::AsyncResolveAliasContext::AsyncResolveAliasContext() = default;
KtlLogContainer::AsyncResolveAliasContext::~AsyncResolveAliasContext() = default;
KtlLogContainer::AsyncEnumerateStreamsContext::AsyncEnumerateStreamsContext() = default;
KtlLogContainer::AsyncEnumerateStreamsContext::~AsyncEnumerateStreamsContext() = default;

KtlLogStream::KtlLogStream() = default;
KtlLogStream::~KtlLogStream() = default;
KtlLogStream::AsyncQueryRecordRangeContext::AsyncQueryRecordRangeContext() = default;
KtlLogStream::AsyncQueryRecordRangeContext::~AsyncQueryRecordRangeContext() = default;
KtlLogStream::AsyncQueryRecordContext::AsyncQueryRecordContext() = default;
KtlLogStream::AsyncQueryRecordContext::~AsyncQueryRecordContext() = default;
KtlLogStream::AsyncQueryRecordsContext::AsyncQueryRecordsContext() = default;
KtlLogStream::AsyncQueryRecordsContext::~AsyncQueryRecordsContext() = default;
KtlLogStream::AsyncWriteContext::AsyncWriteContext() = default;
KtlLogStream::AsyncWriteContext::~AsyncWriteContext() = default;
KtlLogStream::AsyncReservationContext::AsyncReservationContext() = default;
KtlLogStream::AsyncReservationContext::~AsyncReservationContext() = default;
KtlLogStream::AsyncReadContext::AsyncReadContext() = default;
KtlLogStream::AsyncReadContext::~AsyncReadContext() = default;
KtlLogStream::AsyncMultiRecordReadContext::AsyncMultiRecordReadContext() = default;
KtlLogStream::AsyncMultiRecordReadContext::~AsyncMultiRecordReadContext() = default;
KtlLogStream::AsyncTruncateContext::AsyncTruncateContext() = default;
KtlLogStream::AsyncTruncateContext::~AsyncTruncateContext() = default;
KtlLogStream::AsyncStreamNotificationContext::AsyncStreamNotificationContext() = default;
KtlLogStream::AsyncStreamNotificationContext::~AsyncStreamNotificationContext() = default;
KtlLogStream::AsyncWriteMetadataContext::AsyncWriteMetadataContext() = default;
KtlLogStream::AsyncWriteMetadataContext::~AsyncWriteMetadataContext() = default;
KtlLogStream::AsyncReadMetadataContext::AsyncReadMetadataContext() = default;
KtlLogStream::AsyncReadMetadataContext::~AsyncReadMetadataContext() = default;
KtlLogStream::AsyncIoctlContext::AsyncIoctlContext() = default;
KtlLogStream::AsyncIoctlContext::~AsyncIoctlContext() = default;
