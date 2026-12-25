#include <string>

// libc++ normally supplies these out-of-line methods with four-byte elements.
// Instantiate them with the same headers and -fshort-wchar as the SF callers.
static_assert(sizeof(wchar_t) == 2);
template class std::basic_string<wchar_t>;
