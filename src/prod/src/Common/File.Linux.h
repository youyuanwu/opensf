#pragma once

#if defined(PLATFORM_UNIX)
#include <string>
import opensf.win32.scalars;
import opensf.win32.records;

extern "C" HANDLE CreateFileW(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
extern "C" BOOL MoveFileExW(LPCWSTR, LPCWSTR, DWORD);
extern "C" BOOL GetFileSizeEx(HANDLE, PLARGE_INTEGER);
extern "C" BOOL SetFilePointerEx(HANDLE, LARGE_INTEGER, PLARGE_INTEGER, DWORD);
extern "C" BOOL ReadFile(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
extern "C" BOOL WriteFile(HANDLE, LPCVOID, DWORD, LPDWORD, LPOVERLAPPED);
extern "C" DWORD GetFileAttributesW(LPCWSTR);
extern "C" BOOL GetFileAttributesExW(LPCWSTR, GET_FILEEX_INFO_LEVELS, LPVOID);
extern "C" BOOL SetFileAttributesW(LPCWSTR, DWORD);
extern DWORD FileGetLastErrorFromErrno(void);
extern DWORD DirGetLastErrorFromErrno();
extern std::string FileNormalizePath(LPCWSTR pathW);
extern bool GlobMatch(const char *str, const char *pat);
#endif
