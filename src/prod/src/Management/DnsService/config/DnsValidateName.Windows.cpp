#include "DnsValidateName.h"
#include <windows.h>
#include <windns.h>

import std;

DNS::DNSNAME_STATUS DNS::IsDnsNameValid(wchar_t const * name)
{
    if (!name) return DNSNAME_INVALID_NAME;
    switch (::DnsValidateName_W(name, DnsNameHostnameFull))
    {
    case ERROR_SUCCESS: return DNSNAME_VALID;
    case DNS_ERROR_NON_RFC_NAME: return DNSNAME_NON_RFC_NAME;
    case DNS_ERROR_INVALID_NAME_CHAR: return DNSNAME_INVALID_NAME_CHAR;
    default: return DNSNAME_INVALID_NAME;
    }
}
