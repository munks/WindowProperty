#pragma once

#include <guiddef.h>

inline constexpr wchar_t CopyPathClsidText[] = L"{801C0DA6-C59E-4C0C-B6B4-D7E5102B24E8}";
inline constexpr GUID CopyPathClsid =
    {0x801c0da6, 0xc59e, 0x4c0c, {0xb6, 0xb4, 0xd7, 0xe5, 0x10, 0x2b, 0x24, 0xe8}};
#ifdef _WIN64
inline constexpr wchar_t CopyPathDllName[] = L"WindowProperty.CopyPath_x64.dll";
#else
inline constexpr wchar_t CopyPathDllName[] = L"WindowProperty.CopyPath_x86.dll";
#endif
