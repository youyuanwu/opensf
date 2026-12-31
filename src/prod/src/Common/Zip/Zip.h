#pragma once

// The Windows ZIP provider exports these entry points; the minizip provider implements the same ABI.
extern "C" int TryZipDirectory(wchar_t const * source, wchar_t const * destination, wchar_t * error, int capacity);
extern "C" int TryUnzipDirectory(wchar_t const * source, wchar_t const * destination, wchar_t * error, int capacity);
