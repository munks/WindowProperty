#pragma once

void DlgFunction_ResetFilter (HWND);
void DlgFunction_SetProperties (HWND, PLONG_PTR, PLONG_PTR);
void DlgFunction_SetFilter (HWND);
void DlgFunction_PropInit (HWND, LONG_PTR[], LONG_PTR[], bool, LPCWSTR);
void DlgFunction_PropButtonState (HWND, int, HWND);
bool DlgFunction_HotkeyValidCheck (HWND, int, int);
