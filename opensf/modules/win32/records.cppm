module;

#include <windows.h>
#include <FileRecords.h>
#include <SocketRecords.h>
#include <wtypes.h>

export module opensf.win32.records;

export using ::FILETIME;
export using ::GET_FILEEX_INFO_LEVELS;
export using ::HDESK;
export using ::HWINSTA;
export using ::LARGE_INTEGER;
export using ::LPCVOID;
export using ::LPDWORD;
export using ::LPFILETIME;
export using ::LPOVERLAPPED;
export using ::LPSECURITY_ATTRIBUTES;
export using ::LPWIN32_FILE_ATTRIBUTE_DATA;
export using ::PLARGE_INTEGER;
export using ::SOCKET_ADDRESS;
export using ::WIN32_FILE_ATTRIBUTE_DATA;
export using ::WIN32_FIND_DATA;

export namespace opensf::win32
{
    inline constexpr auto MaxPath = MAX_PATH;
    inline constexpr auto InvalidFileAttributes = INVALID_FILE_ATTRIBUTES;
    inline const auto InvalidHandleValue = INVALID_HANDLE_VALUE;
}
