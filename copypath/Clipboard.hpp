#pragma once

#include <windows.h>
#include <cstring>
#include <cwchar>

inline HRESULT CopyPathToClipboard(const wchar_t* path)
{
    const SIZE_T size = (wcslen(path) + 1) * sizeof(wchar_t);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, size);
    if (!memory) return E_OUTOFMEMORY;

    void* buffer = GlobalLock(memory);
    if (!buffer) {
        const HRESULT result = HRESULT_FROM_WIN32(GetLastError());
        GlobalFree(memory);
        return result;
    }
    std::memcpy(buffer, path, size);
    GlobalUnlock(memory);

    HWND owner = CreateWindowExW(0, L"STATIC", nullptr, 0, 0, 0, 0, 0,
                                 HWND_MESSAGE, nullptr, nullptr, nullptr);
    HRESULT result = E_FAIL;
    if (owner && OpenClipboard(owner)) {
        if (EmptyClipboard() && SetClipboardData(CF_UNICODETEXT, memory)) {
            memory = nullptr; // The clipboard now owns the allocation.
            result = S_OK;
        }
        CloseClipboard();
    }
    if (owner) DestroyWindow(owner);
    if (memory) GlobalFree(memory);
    return result;
}
