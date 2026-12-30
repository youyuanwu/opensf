// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    class BackupInfo final
        : public KObject<BackupInfo>
    {
    public:
        __declspec(property(get = get_Directory)) KString::CSPtr Directory;
        KString::CSPtr get_Directory() const;

        __declspec(property(get = get_BackupOption)) FABRIC_BACKUP_OPTION Option;
        FABRIC_BACKUP_OPTION get_BackupOption() const;

        __declspec(property(get = get_BackupVersion)) BackupVersion Version;
        BackupVersion get_BackupVersion() const;

        __declspec(property(get = get_BackupStartVersion)) BackupVersion StartVersion;
        BackupVersion get_BackupStartVersion() const;

        __declspec(property(get = get_BackupId)) Common::Guid BackupId;
        Common::Guid get_BackupId() const;

        __declspec(property(get = get_ParentBackupId)) Common::Guid ParentBackupId;
        Common::Guid get_ParentBackupId() const;

    public:
        BackupInfo() noexcept;

        BackupInfo(
            /* [in] */ KString const & directoryPath,
            /* [in] */ FABRIC_BACKUP_OPTION option,
            /* [in] */ BackupVersion version,
            /* [in] */ BackupVersion startVersion,
            /* [in] */ Common::Guid const & backupId,
            /* [in] */ Common::Guid const & parentBackupId,
            /* [in] */ KAllocator & allocator) noexcept;

        BackupInfo(
            /* [in] */ BackupInfo const & other) noexcept;

        BackupInfo & operator=(
            /* [in] */ const BackupInfo & other) noexcept;

    private:
        KString::CSPtr directoryPath_;
        FABRIC_BACKUP_OPTION option_;
        BackupVersion version_;
        BackupVersion startVersion_;
        Common::Guid backupId_;
        Common::Guid parentBackupId_;
    };
}
