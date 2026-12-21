#include "global.hpp"
#include "discord_presence.hpp"
#include "notification_relay.hpp"
#include <shlobj.h>
#include "../copypath/CopyPath.hpp"

//Variable

HMENU me_menu;

MENUITEMINFO 		me_mi = {sizeof(MENUITEMINFO)};
NOTIFYICONDATA 		me_nid = {};
UINT_PTR 			me_timer = 0;

//Internal

#define CHECK_HR(expr) do {hr = (expr); if (FAILED(hr)) goto Final; } while (0)
#define CHECK_HR_REMOVE(expr) do {hr = (expr); if (FAILED(hr)) goto Failed; } while (0)

static bool Menu_SetStartup (BOOL add) {
	HRESULT hr;
	bool	rtn = false;
	CComPtr<ITaskService> 		tsvc;
	CComPtr<ITaskFolder> 		tf;
	CComPtr<ITaskDefinition> 	td;
	CComPtr<IRegistrationInfo> 	tri;
	CComPtr<IPrincipal> 		tp;
	CComPtr<ITaskSettings> 		ts;
	CComPtr<ITriggerCollection> ttc;
	CComPtr<ITrigger> 			tt;
	CComPtr<IActionCollection> 	tac;
	CComPtr<IAction> 			ta;
	CComPtr<IExecAction> 		tea;
	CComPtr<IRegisteredTask> 	tr;
	wchar_t				path[MAX_PATH] = {};

	CHECK_HR(tsvc.CoCreateInstance(CLSID_TaskScheduler));

	CHECK_HR(tsvc->Connect(_variant_t(), _variant_t(), _variant_t(), _variant_t()));

	CHECK_HR(tsvc->GetFolder(_bstr_t(L"\\"), &tf));

	if (!add) {
		rtn = FAILED(tf->DeleteTask(_bstr_t(L"WindowProperty"), 0));
		goto Final;
	}

	CHECK_HR_REMOVE(tsvc->NewTask(0, &td));

	CHECK_HR_REMOVE(td->get_RegistrationInfo(&tri));
	tri->put_Author(_bstr_t(L"Duality"));

	CHECK_HR_REMOVE(td->get_Principal(&tp));
	tp->put_RunLevel(TASK_RUNLEVEL_HIGHEST);
	tp->put_LogonType(TASK_LOGON_INTERACTIVE_TOKEN);

	CHECK_HR_REMOVE(td->get_Settings(&ts));
	ts->put_StartWhenAvailable(VARIANT_TRUE);
	ts->put_DisallowStartIfOnBatteries(VARIANT_TRUE);
	ts->put_StopIfGoingOnBatteries(VARIANT_TRUE);

	CHECK_HR_REMOVE(td->get_Triggers(&ttc));
	ttc->Create(TASK_TRIGGER_LOGON, &tt);

	CHECK_HR_REMOVE(td->get_Actions(&tac));
	tac->Create(TASK_ACTION_EXEC, &ta);

	CHECK_HR_REMOVE(ta->QueryInterface(IID_IExecAction, (LPVOID*)&tea));
	GetModuleFileName(nullptr, path, MAX_PATH);
	tea->put_Path(_bstr_t(path));
	tea->put_Arguments(_bstr_t(L"-hide"));

	CHECK_HR_REMOVE(tf->RegisterTaskDefinition(
		_bstr_t(L"WindowProperty"),
		td,
		TASK_CREATE_OR_UPDATE,
		_variant_t(),
		_variant_t(),
		TASK_LOGON_INTERACTIVE_TOKEN,
		_variant_t(L""),
		&tr
	));

	return true;

	Failed:
	rtn = SUCCEEDED(tf->DeleteTask(_bstr_t(L"WindowProperty"), 0));
	Final:
	return rtn;
}

static void Menu_SetRTContext (BOOL add) {
	HKEY tmpkey;
	HKEY tmpkey2;
	wchar_t path[MAX_PATH];
	wchar_t regval[MAX_PATH];
	
	GetModuleFileName(nullptr, path, MAX_PATH);
	
	RegCreateKeyEx(HKEY_CURRENT_USER, L"SOFTWARE\\Classes\\exefile\\shell\\WindowPropertyRTChecker", 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &tmpkey, nullptr);
	if (!add) {
		RegDeleteTree(tmpkey, nullptr);
		RegCloseKey(tmpkey);
		RegDeleteKey(HKEY_CURRENT_USER, L"SOFTWARE\\Classes\\exefile\\shell\\WindowPropertyRTChecker");
	} else {
		wcscpy_s(regval, ARRAYSIZE(regval), BUTTON_RUNTIME_CAPTION);
		RegSetValueEx(tmpkey, nullptr, 0, REG_SZ, (BYTE*)regval, (DWORD)((wcslen(regval) + 1) * 2));
		swprintf_s(regval, ARRAYSIZE(regval), L"\"%ls\",0", path);
		RegSetValueEx(tmpkey, L"Icon", 0, REG_SZ, (BYTE*)regval, (DWORD)((wcslen(regval) + 1) * 2));
		RegCreateKeyEx(tmpkey, L"command", 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &tmpkey2, nullptr);
		swprintf_s(regval, ARRAYSIZE(regval), L"\"%ls\" -rtcheck \"%%1\"", path);
		RegSetValueEx(tmpkey2, nullptr, 0, REG_SZ, (BYTE*)regval, (DWORD)((wcslen(regval) + 1) * 2));
		RegCloseKey(tmpkey);
		RegCloseKey(tmpkey2);
	}
}

static void CALLBACK Menu_DeleteNotifyIcon (HWND hwnd, UINT uMsg, UINT_PTR idEvent, DWORD dwTime) {
	//Remove Info
	ZeroMemory(me_nid.szInfo, sizeof(me_nid.szInfo));
	Shell_NotifyIcon(NIM_MODIFY, &me_nid);
	
	KillTimer(nullptr, me_timer);
	me_timer = 0;
}

//External

bool Menu_TaskSchedulerInit () {
	HRESULT hr;
	CComPtr<ITaskService> 		tsvc;
	CComPtr<ITaskFolder> 		tf;
	CComPtr<IRegisteredTask> 	tr;

	hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	if (FAILED(hr)) { return false; }
	
	(void)CoInitializeSecurity(nullptr, -1, nullptr, nullptr, RPC_C_AUTHN_LEVEL_PKT_PRIVACY, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, 0, nullptr);

	hr = tsvc.CoCreateInstance(CLSID_TaskScheduler);
	if (FAILED(hr)) { CoUninitialize(); return false; }

	hr = tsvc->Connect(_variant_t(), _variant_t(), _variant_t(), _variant_t());
	if (FAILED(hr)) { CoUninitialize(); return false; }
	
	hr = tsvc->GetFolder(_bstr_t(L"\\"), &tf);
	if (FAILED(hr)) { CoUninitialize(); return false; }

	hr = tf->GetTask(_bstr_t(L"WindowProperty"), &tr);
	Menu_SetMenuState(TN_MENU_INIT, SUCCEEDED(hr));

	return true;
}

void Menu_SetMenuState (WORD message, BOOL on) {
	me_mi.fMask = MIIM_STATE;
	GetMenuItemInfo(me_menu, MAKELONG(ID_BUTTON_ICON, message), false, &me_mi);
	if (on) {
		me_mi.fState |= MFS_CHECKED;
	} else {
		me_mi.fState &= ~MFS_CHECKED;
	}
	SetMenuItemInfo(me_menu, MAKELONG(ID_BUTTON_ICON, message), false, &me_mi);
}

void Menu_SetMenuString (WORD message, LPWSTR str) {
	me_mi.fMask = MIIM_STRING;
	me_mi.dwTypeData = str;
	SetMenuItemInfo(me_menu, MAKELONG(ID_BUTTON_ICON, message), false, &me_mi);
}

static constexpr LPCWSTR CopyPathKeys[] = {
	L"Software\\Classes\\*\\shell\\WindowProperty.CopyPath",
	L"Software\\Classes\\Directory\\shell\\WindowProperty.CopyPath",
};

static bool Menu_IsCopyPathEnabled() {
	for (auto key : CopyPathKeys) {
		HKEY registered;
		if (RegOpenKeyExW(HKEY_CURRENT_USER, key, 0, KEY_QUERY_VALUE, &registered) != ERROR_SUCCESS) {
			return false;
		}
		RegCloseKey(registered);
	}
	return true;
}

static const std::wstring CopyPathClassKey = std::wstring(L"Software\\Classes\\CLSID\\") + CopyPathClsidText;

static void Menu_RemoveCopyPath() {
	for (auto key : CopyPathKeys) {
		RegDeleteTreeW(HKEY_CURRENT_USER, key);
	}
	RegDeleteTreeW(HKEY_CURRENT_USER, CopyPathClassKey.c_str());
}

static bool Menu_RegisterCopyPath() {
	std::wstring dllPath(32768, L'\0');
	const DWORD capacity = static_cast<DWORD>(dllPath.size());
	const DWORD length = GetModuleFileNameW(nullptr, dllPath.data(), capacity);
	if (!length || length >= capacity) return false;

	dllPath.resize(length);
	dllPath.resize(dllPath.find_last_of(L'\\') + 1);
	dllPath += CopyPathDllName;
	const DWORD attributes = GetFileAttributesW(dllPath.c_str());
	if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY)) return false;

	const std::wstring server = CopyPathClassKey + L"\\InprocServer32";
	if (RegSetKeyValueW(HKEY_CURRENT_USER, server.c_str(), nullptr, REG_SZ, dllPath.c_str(),
			static_cast<DWORD>((dllPath.size() + 1) * sizeof(wchar_t))) != ERROR_SUCCESS ||
		RegSetKeyValueW(HKEY_CURRENT_USER, server.c_str(), L"ThreadingModel", REG_SZ,
			L"Apartment", sizeof(L"Apartment")) != ERROR_SUCCESS) {
		Menu_RemoveCopyPath();
		return false;
	}

	for (auto key : CopyPathKeys) {
		const std::wstring commandKey = std::wstring(key) + L"\\command";
		if (RegSetKeyValueW(HKEY_CURRENT_USER, commandKey.c_str(), L"DelegateExecute", REG_SZ,
				CopyPathClsidText, sizeof(CopyPathClsidText)) != ERROR_SUCCESS ||
			RegSetKeyValueW(HKEY_CURRENT_USER, commandKey.c_str(), nullptr, REG_SZ,
				L"", sizeof(L"")) != ERROR_SUCCESS ||
			RegSetKeyValueW(HKEY_CURRENT_USER, key, L"MultiSelectModel", REG_SZ,
				L"Single", sizeof(L"Single")) != ERROR_SUCCESS ||
			RegSetKeyValueW(HKEY_CURRENT_USER, key, nullptr, REG_SZ,
				MENU_COPY_PATH_TEXT, sizeof(MENU_COPY_PATH_TEXT)) != ERROR_SUCCESS) {
			Menu_RemoveCopyPath();
			return false;
		}
	}
	return true;
}

void Menu_ExecuteNotifyEvent (WORD message) {
	RECT rect;
	BOOL changed;
	
	switch (message) {
		case TN_MENU_COPY_PATH: {
			if (Menu_IsCopyPathEnabled()) {
				Menu_RemoveCopyPath();
			} else if (!Menu_RegisterCopyPath()) {
				MessageBoxW(m_main, MENU_COPY_PATH_ERROR_TEXT, L"WindowProperty", MB_OK | MB_ICONERROR);
			}
			SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
			Menu_SetMenuState(TN_MENU_COPY_PATH, Menu_IsCopyPathEnabled());
			break;
		}
		case TN_MENU_NOTIFICATION_RELAY: {
			const bool wasRunning = NotificationRelay_IsRunning();
			DWORD saved = 0;
			DWORD size = sizeof(saved);
			const DWORD enabled = !(RegGetValueW(m_regset, nullptr, L"RelayEnabled",
				RRF_RT_REG_DWORD, nullptr, &saved, &size) == ERROR_SUCCESS && saved == 1);
			if (enabled && !NotificationRelay_Start(m_main, NOTIFICATION_RELAY_TIMER)) {
				MessageBoxW(m_main, MENU_NOTIFICATION_RELAY_ERROR_TEXT, L"WindowProperty", MB_OK | MB_ICONERROR);
				break;
			}
			if (RegSetValueExW(m_regset, L"RelayEnabled", 0, REG_DWORD,
				reinterpret_cast<const BYTE*>(&enabled), sizeof(enabled)) != ERROR_SUCCESS) {
				if (!wasRunning && enabled) {
					KillTimer(m_main, NOTIFICATION_RELAY_TIMER);
					NotificationRelay_Stop();
				}
				MessageBoxW(m_main, MENU_NOTIFICATION_RELAY_SAVE_ERROR_TEXT, L"WindowProperty", MB_OK | MB_ICONERROR);
				break;
			}
			if (!enabled) {
				KillTimer(m_main, NOTIFICATION_RELAY_TIMER);
				NotificationRelay_Stop();
			}
			Menu_SetMenuState(TN_MENU_NOTIFICATION_RELAY, enabled);
			break;
		}
		case TN_MENU_NOTIFICATION_RELAY_SETTINGS: {
			NotificationRelay_ShowSettings(m_main);
			break;
		}
		case TN_MENU_DISCORD: {
			DiscordPresence_ShowSettings();
			break;
		}
		case TN_MENU_CLOSE: {
			PostQuitMessage(0);
			return;
		}
		case TN_MENU_LOG: {
			if(!IsWindowVisible(l_window)) {
				//Set Log Window Position
				GetWindowRect(m_main, &rect);
				SetWindowPos(l_window, HWND_TOPMOST, rect.left + 20, rect.top + 20, 0, 0, SWP_NOSIZE);
			}
			//Show Log Window
			ShowWindow(l_window, SW_SHOW);
			break;
		}
		case TN_MENU_MOVE:
		case TN_MENU_CLIP:
		case TN_MENU_INIT:
		case TN_MENU_RT: {
			me_mi.fMask = MIIM_STATE;
			GetMenuItemInfo(me_menu, MAKELONG(ID_BUTTON_ICON, message), false, &me_mi);
			me_mi.fState ^= MFS_CHECKED;
			SetMenuItemInfo(me_menu, MAKELONG(ID_BUTTON_ICON, message), false, &me_mi);
			changed = ((me_mi.fState & MFS_CHECKED) == MFS_CHECKED) ? BST_CHECKED : BST_UNCHECKED;
			switch (message) {
				case TN_MENU_MOVE:
					Hook_MoveHotkeyRegister(changed);
					break;
				case TN_MENU_CLIP:
					Hook_ClipHotkeyRegister(changed);
					break;
				case TN_MENU_INIT:
					me_mi.fState = Menu_SetStartup(changed) ? MFS_CHECKED : MFS_UNCHECKED;
					SetMenuItemInfo(me_menu, MAKELONG(ID_BUTTON_ICON, message), false, &me_mi);
					break;
				case TN_MENU_RT:
					Menu_SetRTContext(changed);
					break;
			}
			break;
		}
	}
}

BOOL Menu_AddNotifyIcon () {
	me_nid.cbSize = sizeof(NOTIFYICONDATA);
	me_nid.hWnd = m_main;
	me_nid.uID = 0;
	me_nid.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
	me_nid.uCallbackMessage = WM_ICONNOTIFY;
	wcscpy_s(me_nid.szTip, ARRAYSIZE(me_nid.szTip), WINDOW_MAIN_CAPTION);
	me_nid.hIcon = LoadIcon(m_hInstance, MAKEINTRESOURCE(ID_ICON));
	
	if (!Shell_NotifyIcon(NIM_ADD, &me_nid)) {
		return FALSE;
	}

	// Use the current notification-area protocol after the icon has been added.
	me_nid.uVersion = NOTIFYICON_VERSION_4;
	Shell_NotifyIcon(NIM_SETVERSION, &me_nid);
	return TRUE;
}

void Menu_RemoveNotifyIcon () {
	me_nid.hWnd = m_main;
	me_nid.uID = 0;
	Shell_NotifyIcon(NIM_DELETE, &me_nid);
}

void Menu_InfoNotifyIcon (LPCWSTR title, LPCWSTR info, int len) {
	//Log
	Log_Message(LOG_FORMAT_NORMAL, title, info);
	
	//Init
	me_nid.uFlags = NIF_INFO;
	me_nid.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND;
	
	//Add Info
	wcscpy_s(me_nid.szInfoTitle, ARRAYSIZE(me_nid.szInfoTitle), title);
	wcscpy_s(me_nid.szInfo, ARRAYSIZE(me_nid.szInfo), info);
	
	Shell_NotifyIcon(NIM_MODIFY, &me_nid);
	
	//Wait
	if (me_timer) {
		KillTimer(nullptr, me_timer);
	}
	me_timer = SetTimer(nullptr, NOTIFY_DELETE, len, Menu_DeleteNotifyIcon);
}

void Menu_MakeMenu () {
	me_menu = CreatePopupMenu();
	
	AppendMenu(me_menu, MF_STRING | MF_UNCHECKED, MAKELONG(ID_BUTTON_ICON, TN_MENU_MOVE), MENU_MOVE_TEXT);
	AppendMenu(me_menu, MF_STRING | MF_UNCHECKED, MAKELONG(ID_BUTTON_ICON, TN_MENU_CLIP), MENU_CLIP_TEXT);
	AppendMenu(me_menu, MF_STRING | MF_UNCHECKED, MAKELONG(ID_BUTTON_ICON, TN_MENU_INIT), MENU_START_TEXT);
	AppendMenu(me_menu, MF_STRING | MF_UNCHECKED, MAKELONG(ID_BUTTON_ICON, TN_MENU_RT), MENU_RUNTIME_TEXT);
	AppendMenu(me_menu, MF_STRING, MAKELONG(ID_BUTTON_ICON, TN_MENU_DISCORD), MENU_DISCORD_TEXT);
	AppendMenu(me_menu, MF_STRING, MAKELONG(ID_BUTTON_ICON, TN_MENU_NOTIFICATION_RELAY), MENU_NOTIFICATION_RELAY_TEXT);
	Menu_SetMenuState(TN_MENU_NOTIFICATION_RELAY, NotificationRelay_IsRunning());
	AppendMenu(me_menu, MF_STRING, MAKELONG(ID_BUTTON_ICON, TN_MENU_NOTIFICATION_RELAY_SETTINGS), MENU_NOTIFICATION_RELAY_SETTINGS_TEXT);
	AppendMenu(me_menu, MF_STRING, MAKELONG(ID_BUTTON_ICON, TN_MENU_COPY_PATH), MENU_COPY_PATH_OPTION_TEXT);
	Menu_SetMenuState(TN_MENU_COPY_PATH, Menu_IsCopyPathEnabled());
	AppendMenu(me_menu, MF_SEPARATOR, 0, nullptr);
	AppendMenu(me_menu, MF_STRING | MF_UNCHECKED, MAKELONG(ID_BUTTON_ICON, TN_MENU_LOG), MENU_LOG_TEXT);
	AppendMenu(me_menu, MF_SEPARATOR, 0, nullptr);
	AppendMenu(me_menu, MF_STRING | MF_UNCHECKED, MAKELONG(ID_BUTTON_ICON, TN_MENU_CLOSE), MENU_CLOSE_TEXT);
}
