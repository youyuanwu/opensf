#pragma once

namespace Data::LoggingReplicator
{
    struct IBackupLog
    {
        K_SHARED_INTERFACE(IBackupLog)

    public:
        virtual void SetLastCompletedBackupLogRecord(LogRecordLib::BackupLogRecord const & record) = 0;
        virtual LogRecordLib::BackupLogRecord::CSPtr GetLastCompletedBackupLogRecord() const = 0;
        virtual void UndoLastCompletedBackupLogRecord() = 0;
    };
}
