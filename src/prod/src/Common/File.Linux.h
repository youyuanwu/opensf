#pragma once

#if defined(PLATFORM_UNIX)
import std;
import opensf.win32.scalars;
import opensf.win32.records;

extern "C" HANDLE CreateFileW(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
extern "C" BOOL GetFileSizeEx(HANDLE, PLARGE_INTEGER);
extern "C" BOOL SetFilePointerEx(HANDLE, LARGE_INTEGER, PLARGE_INTEGER, DWORD);
extern "C" BOOL ReadFile(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
extern "C" BOOL WriteFile(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);
extern DWORD FileErrorFromErrno(int error);
extern std::error_code RenamePath(std::filesystem::path const & source, std::filesystem::path const & destination,
    bool overwrite, std::filesystem::file_type type);
extern std::string FileNormalizePath(LPCWSTR pathW);
extern bool GlobMatch(const char *str, const char *pat);
extern bool ReadFileFindData(std::filesystem::directory_entry const & entry, WIN32_FIND_DATA & data);
#endif
