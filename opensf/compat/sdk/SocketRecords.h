#pragma once

#include <FabricAbi.h>

// In-process SDK layouts. The pointers are borrowed, never serialized.
typedef struct sockaddr SOCKADDR, *PSOCKADDR, *LPSOCKADDR;
typedef struct _SOCKET_ADDRESS
{
    LPSOCKADDR lpSockaddr;
    INT iSockaddrLength;
} SOCKET_ADDRESS, *PSOCKET_ADDRESS, *LPSOCKET_ADDRESS;

typedef struct _WSABUF
{
    ULONG len;
    CHAR *buf;
} WSABUF, *LPWSABUF;
