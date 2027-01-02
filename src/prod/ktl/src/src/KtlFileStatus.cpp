module;
#include <cerrno>

module opensf.ktl.file_status;
import std;
import opensf.ktl.trace;
import opensf.ktl.win_error;
import opensf.os.error;

namespace ktl::file
{
    static StatusCode generic_status(int value)
    {
#ifdef EDQUOT
        // std::errc has no quota error. Do not fold it into disk_full.
        if (value == EDQUOT) { return status::quota_exceeded; }
#endif
        switch (static_cast<std::errc>(value))
        {
        case std::errc::text_file_busy:
        case std::errc::read_only_file_system:
        case std::errc::operation_not_permitted:
        case std::errc::permission_denied: return status::access_denied;
        case std::errc::file_exists: return status::object_name_collision;
        case std::errc::bad_address: return status::object_path_invalid;
        case std::errc::is_a_directory: return status::file_is_a_directory;
        case std::errc::too_many_symbolic_link_levels: return status::reparse_point_not_resolved;
        case std::errc::too_many_files_open_in_system:
        case std::errc::too_many_files_open:
        case std::errc::not_enough_memory: return status::insufficient_resources;
        case std::errc::filename_too_long: return status::object_path_syntax_bad;
        case std::errc::no_such_device_or_address:
        case std::errc::no_such_file_or_directory: return status::object_name_not_found;
        case std::errc::no_space_on_device: return status::disk_full;
        case std::errc::directory_not_empty: return status::directory_not_empty;
        case std::errc::not_a_directory: return status::not_a_directory;
        case std::errc::connection_refused: return status::pipe_disconnected;
        case std::errc::broken_pipe:
        case std::errc::connection_reset: return status::pipe_broken;
        case std::errc::bad_file_descriptor: return status::invalid_handle;
        case std::errc::invalid_argument: return status::invalid_parameter;
        case std::errc::io_error: return status::unexpected_io_error;
        case std::errc::invalid_seek: return status::nonexistent_sector;
        case std::errc::illegal_byte_sequence: return status::request_out_of_sequence;
        default:
            KTraceFailedAsyncRequest(status::internal_error, nullptr, value, 0);
            return status::internal_error;
        }
    }
}

ktl::StatusCode ktl::file::to_status(std::error_code error)
{
    if (!error) { return status::success; }
    if (error.category() == std::system_category())
    {
        error = opensf::os::native_error_code(error.value());
    }
    if (error.category() == std::generic_category()) { return generic_status(error.value()); }
    if (error.category() != opensf::os::windows_error_code(0).category()) { return status::internal_error; }

    switch (error.value())
    {
    case WinError::invalid_function: return status::invalid_device_request;
    case WinError::file_not_found: return status::object_name_not_found;
    case WinError::path_not_found: return status::object_path_not_found;
    case WinError::access_denied:
    case WinError::write_protect: return status::access_denied;
    case WinError::invalid_handle: return status::invalid_handle;
    case WinError::too_many_open_files:
    case WinError::not_enough_memory:
    case WinError::out_of_memory:
    case WinError::no_system_resources: return status::insufficient_resources;
    case WinError::crc: return status::crc_error;
    case WinError::seek: return status::nonexistent_sector;
    case WinError::write_fault:
    case WinError::read_fault:
    case WinError::io_device: return status::unexpected_io_error;
    case WinError::sharing_violation:
    case WinError::lock_violation: return status::sharing_violation;
    case WinError::handle_eof: return status::end_of_file;
    case WinError::handle_disk_full:
    case WinError::disk_full: return status::disk_full;
    case WinError::not_supported: return status::not_supported;
    case WinError::file_exists:
    case WinError::already_exists: return status::object_name_collision;
    case WinError::invalid_parameter: return status::invalid_parameter;
    case WinError::broken_pipe: return status::pipe_broken;
    case WinError::open_failed:
    case WinError::net_open_failed: return status::open_failed;
    case WinError::invalid_name:
    case WinError::no_unicode_translation: return status::object_name_invalid;
    case WinError::dir_not_empty: return status::directory_not_empty;
    case WinError::bad_pathname: return status::object_path_invalid;
    case WinError::busy: return status::resource_in_use;
    case WinError::filename_exced_range: return status::object_path_syntax_bad;
    case WinError::file_too_large: return status::file_too_large;
    case WinError::directory: return status::not_a_directory;
    case WinError::operation_aborted: return status::cancelled;
    case WinError::not_found: return status::not_found;
    case WinError::disk_quota_exceeded:
    case WinError::not_enough_quota: return status::quota_exceeded;
    case WinError::timeout: return status::io_timeout;
    default: return status::internal_error;
    }
}
