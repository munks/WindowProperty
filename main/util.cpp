#include "global.hpp"

//Variable

LONG_PTR u_filter[2][2] = {{WS_VISIBLE, 0}, {0, WS_EX_TOOLWINDOW | WS_EX_NOREDIRECTIONBITMAP | WS_EX_NOACTIVATE}};

//Internal

static wchar_t* Util_GetHotkeyRegkey (DWORD hotkey) {
	static wchar_t str[20] = {0};
	
	switch (hotkey) {
		case HOTKEY_MOVE:
			wcscpy_s(str, ARRAYSIZE(str), L"MoveActiveKey");
			break;
		case HOTKEY_CURSOR:
			wcscpy_s(str, ARRAYSIZE(str), L"CursorActiveKey");
			break;
		default:
			return nullptr;
	}
	
	return str;
}

//External

bool operator==(RECT src, RECT cmp) {
	if (src.left != cmp.left) {
		return false;
	}
	if (src.top != cmp.top) {
		return false;
	}
	if (src.right != cmp.right) {
		return false;
	}
	if (src.bottom != cmp.bottom) {
		return false;
	}
	return true;
}

bool operator!=(RECT src, RECT cmp) {
	if (src.left != cmp.left) {
		return true;
	}
	if (src.top != cmp.top) {
		return true;
	}
	if (src.right != cmp.right) {
		return true;
	}
	if (src.bottom != cmp.bottom) {
		return true;
	}
	return false;
}

ULONG Util_GetProcessID (HWND hwnd) {
	ULONG idProc;
	
	GetWindowThreadProcessId(hwnd, &idProc);
	
	return idProc;
}

bool Util_WindowFilter (HWND hwnd) {
	int style = GetWindowStyle(hwnd);
	int exstyle = GetWindowExStyle(hwnd);
	
	//Include
	if ((style & u_filter[0][0]) != u_filter[0][0]) {
		return false;
	}
	if ((exstyle & u_filter[1][0]) != u_filter[1][0]) {
		return false;
	}
	//Exclude
	if (style & u_filter[0][1]) {
		return false;
	}
	if (exstyle & u_filter[1][1]) {
		return false;
	}
	
	return true;
}

DWORD Util_GetHotkey (DWORD hotkey, int type) {
	DWORD tmp = 0, rtn = 0;
	DWORD size;
	LSTATUS result;
	WORD data;
	BYTE vk, ak;
	
	result = RegGetValue(m_regkey, nullptr, Util_GetHotkeyRegkey(hotkey), RRF_RT_DWORD, nullptr, &tmp, &(size = 4));
	
	if (result) {
		return 0;
	}
	
	data = LOWORD(tmp);
	vk = LOBYTE(data);
	ak = HIBYTE(data);
	
	switch (type) {
		case HK_TYPE_VK:
			return vk;
		case HK_TYPE_AK:
			rtn = 0;
			if (ak & HOTKEYF_ALT) { rtn |= MOD_ALT; }
			if (ak & HOTKEYF_CONTROL) { rtn |= MOD_CONTROL; }
			if (ak & HOTKEYF_SHIFT) { rtn |= MOD_SHIFT; }
			return rtn;
		case HK_TYPE_ALL:
			return tmp;
	}

	return 0;
}

LPWSTR Util_GetHotkeyString (DWORD hotkey) {
	static wchar_t out[30] = {0};
	DWORD tmp = 0;
	DWORD size = 0;
	LSTATUS result;
	WORD data;
	BYTE vk, ak;
	
	result = RegGetValue(m_regkey, nullptr, Util_GetHotkeyRegkey(hotkey), RRF_RT_DWORD, nullptr, &tmp, &(size = 4));
	
	if (result) {
		wcscpy_s(out, ARRAYSIZE(out), VK_NONE);
		return out;
	}
	
	data = LOWORD(tmp);
	vk = LOBYTE(data);
	ak = HIBYTE(data);
	
	out[0] = L'\0';
	if (ak & HOTKEYF_CONTROL) { wcscat_s(out, ARRAYSIZE(out), L"C"); }
	if (ak & HOTKEYF_SHIFT) { wcscat_s(out, ARRAYSIZE(out), L"S"); }
	if (ak & HOTKEYF_ALT) { wcscat_s(out, ARRAYSIZE(out), L"A"); }
	if (ak) { wcscat_s(out, ARRAYSIZE(out), L" + "); }
	wcscat_s(out, ARRAYSIZE(out), VirtualKeyCodeText(vk));
	
	return out;
}

LSTATUS Util_SetHotkey (DWORD hotkey, DWORD vk) {
	wchar_t* keystr = Util_GetHotkeyRegkey(hotkey);
	
	if (keystr == nullptr) {
		return ERROR_INVALID_DATA;
	}
	
	return RegSetValueEx(m_regkey, keystr, 0, REG_DWORD, (BYTE*)&vk, sizeof(DWORD));
}

void Util_PrintWindowsLastErrorInternal (LPCWSTR file, LPCWSTR func, int line) {
	wchar_t txt[260];
	LPWSTR msg = nullptr;
	
	FormatMessage(	FORMAT_MESSAGE_ALLOCATE_BUFFER |
					FORMAT_MESSAGE_FROM_SYSTEM | 
					FORMAT_MESSAGE_IGNORE_INSERTS,
					nullptr, GetLastError(), MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
					(LPWSTR)&msg, 0, nullptr);
	swprintf_s(txt, ARRAYSIZE(txt), L"In File: %s\nIn Function: %s\nIn Line: %d\nError Code: %d\n%ls", file, func, line, GetLastError(), msg);
	MessageBox(nullptr, txt, L"GetLastError", MB_OK);
	
	LocalFree(msg);
}

void Util_PrintInt (int i) {
	char txt[260];
	
	sprintf_s(txt, ARRAYSIZE(txt), "%d", i);
	MessageBoxA(nullptr, txt, "Num.", MB_OK);
}

void Util_PrintString (const wchar_t* str) {
	MessageBox(nullptr, str, L"Str.", MB_OK);
}

DWORD Util_GetWDAState (HWND hwnd) {
	DWORD wda;
	
	GetWindowDisplayAffinity(hwnd, &wda);
	
	return wda;
}
