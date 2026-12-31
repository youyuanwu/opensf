module;

#include "../../os/File.h"

export module opensf.os.file;

export namespace opensf::os
{
    using ::opensf::os::file;
    using ::opensf::os::file_access;
    using ::opensf::os::file_creation;
    using ::opensf::os::file_lock;
    using ::opensf::os::file_share;
    using ::opensf::os::file_metadata;
    using ::opensf::os::flush_volume;
    using ::opensf::os::metadata;
    using ::opensf::os::set_file_attributes;
    using ::opensf::os::unlink_file;
    using ::opensf::os::replace_file;
    using ::opensf::os::rename_replace;
    using ::opensf::os::to_system_time;
    using ::opensf::os::file_name_matches;
    using ::opensf::os::file_options;
    using ::opensf::os::file_timestamp;
    using ::opensf::os::rename_no_replace;
    using ::opensf::os::exchange_paths;
}
