#pragma once

#if defined(PLATFORM_UNIX)
import std;
import opensf.win32.scalars;
import opensf.win32.records;

extern DWORD FileErrorFromErrno(int error);
extern std::error_code RenamePath(std::filesystem::path const & source, std::filesystem::path const & destination,
    bool overwrite, std::filesystem::file_type type);
extern std::string FileNormalizePath(LPCWSTR pathW);
extern bool GlobMatch(const char *str, const char *pat);
extern bool ReadFileFindData(std::filesystem::directory_entry const & entry, WIN32_FIND_DATA & data);
#endif
