#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
// This application uses ANSI Win32 strings and ANSI clipboard data.
// Keep resource macros and generic Win32 calls consistent even if the
// calling build environment defines UNICODE globally.
#undef UNICODE
#undef _UNICODE
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
