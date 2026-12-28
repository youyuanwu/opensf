// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <windows.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <netdb.h>

#define IN6ADDR_IS6TO4(a) ((a)->sin6_addr.s6_addr16[0] == 0x2002)
#define IN6ADDR_ISISATAP(a)                                                                                  \
    (((a)->sin6_addr.s6_addr16[0] == 0xfe80) &&                                                              \
     (((a)->sin6_addr.s6_addr16[1] == 0x0000) || ((a)->sin6_addr.s6_addr16[1] == 0x0200)) &&                 \
     ((a)->sin6_addr.s6_addr16[2] == 0x5efe))
#define WSABASEERR 10000
#define WSAAPI
#define WSAECONNABORTED (WSABASEERR + 53)
#define SD_RECEIVE 0x00
#define SD_SEND 0x01
#define SD_BOTH 0x02
#define INVALID_SOCKET (SOCKET)(~0)
#define SOCKET_ERROR (-1)
#define IN6ADDR_LINKLOCALPREFIX_LENGTH 64

typedef struct in_addr IN_ADDR, *PIN_ADDR, *LPIN_ADDR;

typedef struct in6_addr IN6_ADDR, *PIN6_ADDR, *LPIN6_ADDR;

typedef sa_family_t ADDRESS_FAMILY;
typedef struct sockaddr SOCKADDR, *PSOCKADDR, *LPSOCKADDR;
typedef struct _SOCKET_ADDRESS
{
    LPSOCKADDR lpSockaddr;
    INT iSockaddrLength;
} SOCKET_ADDRESS, *PSOCKET_ADDRESS, *LPSOCKET_ADDRESS;
typedef sockaddr_storage SOCKADDR_STORAGE;
typedef SOCKADDR_STORAGE *PSOCKADDR_STORAGE, *LPSOCKADDR_STORAGE;
typedef enum
{
    ScopeLevelInterface = 1,
    ScopeLevelLink = 2,
    ScopeLevelSubnet = 3,
    ScopeLevelAdmin = 4,
    ScopeLevelSite = 5,
    ScopeLevelOrganization = 8,
    ScopeLevelGlobal = 14,
    ScopeLevelCount = 16
} SCOPE_LEVEL;
typedef struct _WSABUF
{
    ULONG len;
    CHAR *buf;
} WSABUF, *LPWSABUF;

typedef int SOCKET;
typedef struct sockaddr_in SOCKADDR_IN, *PSOCKADDR_IN, *LPSOCKADDR_IN;

typedef sockaddr_in6 SOCKADDR_IN6, *PSOCKADDR_IN6, *LPSOCKADDR_IN6;

typedef addrinfo ADDRINFOW;
typedef ADDRINFOW *PADDRINFOW;
