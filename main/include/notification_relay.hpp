#pragma once

#include <windows.h>

inline constexpr UINT_PTR NOTIFICATION_RELAY_TIMER = 3;

void NotificationRelay_ShowDetails (HWND hwnd, const wchar_t* uri);
void NotificationRelay_ShowSettings (HWND hwnd);
bool NotificationRelay_IsRunning ();
bool NotificationRelay_Start (HWND hwnd, UINT_PTR timerId);
void NotificationRelay_Poll (HWND hwnd);
void NotificationRelay_Stop ();
