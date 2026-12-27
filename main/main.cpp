#include "global.hpp"
#include "discord_presence.hpp"
#include "notification_relay.hpp"
#include <vector>

//Variable

HWND m_main;
HBRUSH m_hbrush;
HINSTANCE m_hInstance;
HFONT m_font;
HKEY m_regkey;
HKEY m_regset;

static UINT WM_TASKBARCREATED = RegisterWindowMessage(L"TaskbarCreated");
static constexpr UINT_PTR TRAY_RETRY_TIMER = 2;
static constexpr UINT TRAY_RETRY_INTERVAL_MS = 1000;
static constexpr UINT TRAY_RETRY_MAX_ATTEMPTS = 30;
static UINT m_trayRetryAttempts;

//Internal
#define CreateButtonMacro(h, id, cb, x, y, cx, cy) Control_CreateButton(h, BUTTON_##id##_CAPTION, BUTTON_##id##_TOOLTIP, cb, x, y, cx, cy, ID_BUTTON_##id)

static void Main_DeleteRegistryVer0() {
	int idx = 0;
	DWORD len;
	wchar_t key[256];
	
	while (RegEnumKeyEx(m_regset, idx, key, &(len = 256), nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS) {
		RegDeleteTree(m_regset, key);
		RegDeleteKey(m_regset, key);
	}
}
static void Main_DeleteRegistryVer1() {
	HKEY tmpkey;

	RegCreateKeyEx(HKEY_CURRENT_USER, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Run", 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &tmpkey, nullptr);
	RegDeleteValue(tmpkey, L"WindowProperty");
	RegCloseKey(tmpkey);
}

static void Main_VersionCheck (DWORD ver) {
	DWORD reg, size;
	
	RegGetValue(m_regkey, nullptr, L"Version", RRF_RT_REG_DWORD, nullptr, &(reg = 0), &(size = sizeof(DWORD)));

	switch (reg) {
		case 0:
			Main_DeleteRegistryVer0();
			[[fallthrough]];
		case 1:
			Main_DeleteRegistryVer1();
			[[fallthrough]];
		case 2:
			break;
		case 3:
			break;
	}

	RegSetValueEx(m_regkey, L"Version", 0, REG_DWORD, (BYTE*)&ver, sizeof(DWORD));
}

// Window-management calls can synchronously wait for the target window procedure.
// Keep that wait bounded, without changing the target process or its threads.
static bool Main_IsWindowResponsive (HWND hwnd) {
	DWORD_PTR result;

	return SendMessageTimeout(hwnd, WM_NULL, 0, 0, SMTO_ABORTIFHUNG,
			500, &result) != 0;
}

// Explorer can still be creating its notification area when a logon task runs.
// Retry NIM_ADD for a bounded period, and use the same path after Explorer restarts.
static void Main_StartTrayIconRegistration (HWND hwnd) {
	KillTimer(hwnd, TRAY_RETRY_TIMER);
	m_trayRetryAttempts = 0;

	if (Menu_AddNotifyIcon()) {
		return;
	}

	OutputDebugString(L"WindowProperty: Shell_NotifyIcon(NIM_ADD) failed; retrying.\n");
	SetTimer(hwnd, TRAY_RETRY_TIMER, TRAY_RETRY_INTERVAL_MS, nullptr);
}

static void Main_RetryTrayIconRegistration (HWND hwnd) {
	if (Menu_AddNotifyIcon()) {
		KillTimer(hwnd, TRAY_RETRY_TIMER);
		return;
	}

	if (++m_trayRetryAttempts >= TRAY_RETRY_MAX_ATTEMPTS) {
		KillTimer(hwnd, TRAY_RETRY_TIMER);
		OutputDebugString(L"WindowProperty: notification area was unavailable after tray-icon retries.\n");
	}
}

static LRESULT CALLBACK MainProc (HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	HWND tmphwnd;
	wchar_t pidhwnd[10]		= {0};
	wchar_t text[4]			= {0};
	wchar_t name[30]		= {0};
	wchar_t path[MAX_PATH]	= {0};
	BYTE alpha;
	int value;
	BOOL changed;
	POINT cursor;
	
	#ifdef _DEBUG
	Debug_ConvertWindowMessage(uMsg);
	#endif

	if (uMsg == WM_TASKBARCREATED) {
		// Explorer discarded all notification icons while it restarted.
		Main_StartTrayIconRegistration(hwnd);
		return 0;
	}
	
	WindowEventCase(uMsg) {
		WindowEvent(WM_TIMER) {
			if (wParam == NOTIFICATION_RELAY_TIMER) {
				NotificationRelay_Poll(hwnd);
				return 0;
			}
			if (wParam == TRAY_RETRY_TIMER) {
				Main_RetryTrayIconRegistration(hwnd);
				return 0;
			}
			break;
		}
		WindowEvent(WM_NOTIFY) {
			NotifyEventCase(ListViewMessage()) {
				NotifyEvent(HDN_BEGINTRACK)
				NotifyEvent(HDN_ITEMCHANGING) {
					//Prevent List-View Header Control
					return true;
				}
				NotifyEvent(LVN_ITEMCHANGED) {
					//Set Selected Specific Value
					c_listViewIndex = ListView_GetNextItem(ListViewDialog(), -1, LVNI_FOCUSED | LVNI_SELECTED);
					ListView_GetItemText(ListViewDialog(), c_listViewIndex, 3, pidhwnd, 10);
					pidhwnd[9] = L'\0';

					tmphwnd = (HWND)(UINT_PTR)_wtoi(pidhwnd);
					changed = GetLayeredWindowAttributes(tmphwnd, nullptr, &alpha, nullptr);
					
					Button_SetText(GetDlgItem(hwnd, ID_BUTTON_CAPTURE),
								Util_GetWDAState(tmphwnd) ? BUTTON_CAPTURE_CAPTION : BUTTON_CAPTURE_CAPTION_2);
					swprintf_s(text, ARRAYSIZE(text), L"%d", changed ? (int)ceil(alpha / 255.0 * 100.0) : 100);
					SetDlgItemText(hwnd, ID_EDIT_ALPHA, text);
					break;
				}
			}
			break;
		}
		WindowEvent(WM_SYSCOMMAND) {
			switch (wParam & 0xFFF0) {
				//Hide Window Instead Of Closing
				case SC_CLOSE:
					AnimateWindow(hwnd, 200, AW_HIDE | AW_BLEND);
					return 0;
			}
			[[fallthrough]];
		}
		WindowEvent(WM_SHOWWINDOW) [[fallthrough]];
		WindowEvent(WM_SETFOCUS) {
			Control_RefreshListView();
			break;
		}
		WindowEvent(WM_COMMAND) {
			DialogEventCase(EventDialog()) {
				DialogEvent(ID_BUTTON_PROP)
				DialogEvent(ID_BUTTON_NAME)
				DialogEvent(ID_BUTTON_OPACITY)
				DialogEvent(ID_BUTTON_SCREEN)
				DialogEvent(ID_BUTTON_CMD)
				DialogEvent(ID_BUTTON_CAPTURE)
				DialogEvent(ID_BUTTON_OPEN)
				DialogEvent(ID_BUTTON_MODULE)
				DialogEvent(ID_BUTTON_STOP)
				DialogEvent(ID_BUTTON_RESUME)
				DialogEvent(ID_BUTTON_HOTKEY)
				DialogEvent(ID_BUTTON_FILTER) {
					if (EventMessage() == BN_CLICKED) {
						//Change Window Property
						void (*executionFunc)(HWND, HWND, LPCWSTR) = nullptr;
						bool absolute = false;
						bool requiresResponsiveWindow = false;
						
						switch (EventDialog()) {
							case ID_BUTTON_PROP:
								executionFunc = Process_WindowPropChange; requiresResponsiveWindow = true; break;
							case ID_BUTTON_NAME:
								executionFunc = Process_WindowCaptionChange; requiresResponsiveWindow = true; break;
							case ID_BUTTON_OPACITY:
								executionFunc = Process_WindowOpacityChange; requiresResponsiveWindow = true; break;
							case ID_BUTTON_SCREEN:
								executionFunc = Process_WindowFullScreenChange; requiresResponsiveWindow = true; break;
							case ID_BUTTON_CMD:
							case ID_BUTTON_CAPTURE:
								executionFunc = Process_WindowsDLLHook; break;
							case ID_BUTTON_OPEN:
								executionFunc = Process_OpenDirectory; break;
							case ID_BUTTON_MODULE:
								executionFunc = Process_EnumModule; break;
							case ID_BUTTON_HOTKEY:
								executionFunc = Process_ChangeHotkey; absolute = true; break;
							case ID_BUTTON_FILTER:
								executionFunc = Process_ChangeFilter; absolute = true; break;
							case ID_BUTTON_STOP:
							case ID_BUTTON_RESUME:
								executionFunc = Process_WindowMainThread; break;
						}
						if (absolute) {
							executionFunc(nullptr, nullptr, nullptr);
						} else {
							if (c_listViewIndex == -1) { break; }
							
							if (executionFunc == nullptr) { break; }
							ListView_GetItemText(GetDlgItem(hwnd, ID_LIST), c_listViewIndex, 0, name, 30);
							if (name[0] == L'*') { wcscpy_s(name, ARRAYSIZE(name), name + 1); }
							
							//Selected Process Execution
							ListView_GetItemText(GetDlgItem(hwnd, ID_LIST), c_listViewIndex, 3, pidhwnd, 10);
							pidhwnd[9] = L'\0';

							HWND targetHwnd = (HWND)(UINT_PTR)_wtoi(pidhwnd);
							if (IsWindow(targetHwnd) && (!requiresResponsiveWindow || Main_IsWindowResponsive(targetHwnd))) {
								executionFunc(targetHwnd, (HWND)lParam, name);
							} else {
								Menu_InfoNotifyIcon(name, LOG_NO_OR_NR_WINDOW, 3000);
							}
						}
						Control_RefreshListView();
					}
					break;
				}
				//In hook.cpp
				DialogEvent(ID_BUTTON_MOVE) {
					if (EventMessage() == BN_CLICKED) {
						Hook_MoveHotkeyRegister(Button_GetCheck((HWND)lParam));
					}
					break;
				}
				DialogEvent(ID_BUTTON_CLIP) {
					if (EventMessage() == BN_CLICKED) {
						Hook_ClipHotkeyRegister(Button_GetCheck((HWND)lParam));
					}
					break;
				}
				DialogEvent(ID_EDIT_ALPHA) {
					//Edit Control Limit(0~100)
					if (EventMessage() == EN_UPDATE) {
						value = GetDlgItemInt(hwnd, ID_EDIT_ALPHA, nullptr, false);
						tmphwnd = (HWND)lParam;
						
						Edit_GetText(tmphwnd, text, 4);
						if (value < 0) { value = 0; }
						if (value > 100) { value = 100; }
						if (((text[0] != L'0') || (wcslen(text) < 2)) && (text[0] != L'\0')) {
							if (value == GetDlgItemInt(hwnd, ID_EDIT_ALPHA, nullptr, false)) { break; }
						}
						
						swprintf_s(text, ARRAYSIZE(text), L"%d", value);
						Edit_SetText(tmphwnd, text);
						Edit_SetSel(tmphwnd, 3, 3);
					}
					break;
				}
				DialogEvent(ID_BUTTON_ICON) {
					Menu_ExecuteNotifyEvent(EventMessage());
					break;
				}
			}
			return 0;
		}
		//System Tray Notify Icon
		WindowEvent(WM_ICONNOTIFY) {
			if (lParam == WM_LBUTTONUP) {
				ShowWindow(m_main, SW_RESTORE);
			}
			else if (lParam == WM_RBUTTONUP) {
				GetCursorPos(&cursor);
				SetForegroundWindow(hwnd);
				TrackPopupMenu(me_menu, TPM_LEFTALIGN | TPM_RIGHTBUTTON, cursor.x, cursor.y, 0, hwnd, nullptr);
			}
			break;
		}
		//Prevent Sizing
		WindowEvent(WM_SIZING)
		WindowEvent(WM_SIZE)
		WindowEvent(WM_NCLBUTTONDBLCLK) {
			return true;
		}
		//WM_DESTROY Event for unexpected termination
		WindowEvent(WM_DESTROY) {
			PostQuitMessage(0);
			return 0;
		}
		//Hotkey Processing
		WindowEvent(WM_HOTKEY) {
			if (wParam == HOTKEY_MOVE) {
				Hook_MouseHook();
				
				#ifdef _DEBUG
				puts("Hotkey Pressed: Move Active");
				#endif
				break;
			}
			else if (wParam == HOTKEY_CURSOR) {
				Hook_ClipCursor();
				
				#ifdef _DEBUG
				puts("Hotkey Pressed: Clip Cursor");
				#endif
				break;
			}
			break;
		}
		WindowEvent(WM_CREATE) {
			// CreateWindowEx sends WM_CREATE before it returns, so the global is not
			// assigned yet on the first call. Shell_NotifyIcon requires this valid HWND.
			m_main = hwnd;

			Menu_MakeMenu();
			Main_StartTrayIconRegistration(hwnd);

			//Init Task Scheduler COM And Get Task State
			if (!Menu_TaskSchedulerInit()) {
				OutputDebugString(L"WindowProperty: Task Scheduler initialization failed.\n");
			}
			return 0;
		}
	}
	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI wWinMain (_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPWSTR pCmdLine, _In_ int nCmdShow) {
	bool wndHide = false;
	BYTE regval	= 0;
	DWORD size	= 0;
	WNDCLASSEX wc = {};
	HWND hwndFind;
	LPWSTR* cmdArgs;
	int cmdArgc;

	//Command Line Processing
	cmdArgs = CommandLineToArgvW(pCmdLine, &cmdArgc);
	if (cmdArgs && cmdArgc > 0 && wcscmp(cmdArgs[0], L"--relay-details") == 0) {
		if (cmdArgc != 2) {
			LocalFree(cmdArgs);
			return ERROR_INVALID_PARAMETER;
		}
		const HRESULT apartment = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
		if (SUCCEEDED(apartment)) {
			NotificationRelay_ShowDetails(nullptr, cmdArgs[1]);
			CoUninitialize();
		}
		LocalFree(cmdArgs);
		return 0;
	}

	HANDLE token = nullptr;
	TOKEN_ELEVATION elevation{};
	DWORD elevationSize = 0;
	if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
		const DWORD error = GetLastError();
		LocalFree(cmdArgs);
		return static_cast<int>(error);
	}
	const BOOL queried = GetTokenInformation(token, TokenElevation, &elevation,
		sizeof(elevation), &elevationSize);
	const DWORD tokenError = queried ? ERROR_SUCCESS : GetLastError();
	CloseHandle(token);
	if (!queried) {
		LocalFree(cmdArgs);
		return static_cast<int>(tokenError);
	}
	if (!elevation.TokenIsElevated) {
		std::vector<wchar_t> executable(32768);
		const DWORD length = GetModuleFileNameW(nullptr, executable.data(),
			static_cast<DWORD>(executable.size()));
		if (!length || length >= executable.size()) {
			const DWORD error = length ? ERROR_INSUFFICIENT_BUFFER : GetLastError();
			LocalFree(cmdArgs);
			return static_cast<int>(error);
		}
		SHELLEXECUTEINFOW execution{sizeof(execution)};
		execution.lpVerb = L"runas";
		execution.lpFile = executable.data();
		execution.lpParameters = pCmdLine;
		execution.nShow = nCmdShow;
		const BOOL launched = ShellExecuteExW(&execution);
		const DWORD error = launched ? ERROR_SUCCESS : GetLastError();
		LocalFree(cmdArgs);
		if (!launched && error != ERROR_CANCELLED) {
			MessageBoxW(nullptr, L"Could not restart WindowProperty with administrator privileges.",
				L"WindowProperty", MB_OK | MB_ICONERROR);
		}
		return static_cast<int>(error);
	}
	if (cmdArgs != nullptr) {
		for (int i = 0; i < cmdArgc; i++) {
			if (wcscmp(cmdArgs[i], L"-hide") == 0) { wndHide = true; }
		}
	}
	
	//Duplicate Prevent
	hwndFind = FindWindow(WINDOW_MAIN_NAME, nullptr);
	if (hwndFind != nullptr) {
		ShowWindow(hwndFind, SW_RESTORE);
		SetForegroundWindow(hwndFind);
		return 0;
	}
	
	//Open Registry
	RegDeleteTreeW(HKEY_CURRENT_USER, L"SOFTWARE\\Classes\\exefile\\shell\\WindowPropertyRTChecker");
	RegCreateKeyEx(HKEY_CURRENT_USER, L"SOFTWARE\\Duality\\WindowProperty", 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &m_regkey, nullptr);
	RegCreateKeyEx(m_regkey, L"Settings", 0, nullptr, 0, KEY_ALL_ACCESS, nullptr, &m_regset, nullptr);
	
	Main_VersionCheck(2);
	
	//Set Global Variables
	m_hInstance = hInstance;
	m_hbrush = CreateSolidBrush(RGB(240,240,240));
	m_font = CreateFont(16,0,0,0,0,0,0,0,HANGEUL_CHARSET,3,2,1,
						VARIABLE_PITCH | FF_ROMAN, L"Ebrima");
	RegGetValue(m_regset, nullptr, L"FilterIncludeStyle", RRF_RT_DWORD, nullptr, &u_filter[0][0], &(size = 4));
	RegGetValue(m_regset, nullptr, L"FilterExcludeStyle", RRF_RT_DWORD, nullptr, &u_filter[0][1], &(size = 4));
	RegGetValue(m_regset, nullptr, L"FilterIncludeExStyle", RRF_RT_DWORD, nullptr, &u_filter[1][0], &(size = 4));
	RegGetValue(m_regset, nullptr, L"FilterExcludeExStyle", RRF_RT_DWORD, nullptr, &u_filter[1][1], &(size = 4));
	
	//Control Init
	Control_InitDLL();
	
	
	//Create Window Class (Main)
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = MainProc;
	wc.hInstance = hInstance;
	wc.lpszClassName = WINDOW_MAIN_NAME;
	wc.hbrBackground = m_hbrush;
	wc.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(ID_ICON));
	
	Util_CheckError(RegisterClassEx(&wc));
	
	//Create Main Window
	m_main = CreateWindowEx(WS_EX_TOPMOST, WINDOW_MAIN_NAME, WINDOW_MAIN_CAPTION,
							WS_OVERLAPPED | WS_CAPTION | WS_POPUPWINDOW,
							CW_USEDEFAULT, CW_USEDEFAULT, 710, 335,
							nullptr, nullptr, hInstance, nullptr);
	Util_CheckError(m_main);
	
	//Create Log/Hotkey Window
	Log_CreateWindow(m_main);
	List_CreateWindow(m_main);
	
	//Check Hotkey
	if (Util_GetHotkey(HOTKEY_MOVE, HK_TYPE_VK) == 0) {
		Util_SetHotkey(HOTKEY_MOVE, VK_F3);
	}
	if (Util_GetHotkey(HOTKEY_CURSOR, HK_TYPE_VK) == 0) {
		Util_SetHotkey(HOTKEY_CURSOR, VK_F4);
	}
	
	//Create Button (PROP)
	CreateButtonMacro(m_main, PROP, false, 475, 10, 100, 30);
	
	//Create Button (NAME)
	CreateButtonMacro(m_main, NAME, false, 585, 10, 100, 30);
	
	//Create Button (OPACITY)
	CreateButtonMacro(m_main, OPACITY, false, 475, 45, 100, 30);
	
	//Create Edit (OPACITY-ALPHA)
	Control_CreateEdit(m_main, BUTTON_OPACITY_TOOLTIP, 585, 50, 27, 20, ID_EDIT_ALPHA, L"100");
	
	//Create Static (OPACITY-PERCENTAGE)
	Control_CreateStatic(m_main, 614, 51, 16, 20, ID_STATIC_PERCENTAGE, L"%");
	
	//Create Button (FULL SCREEN)
	CreateButtonMacro(m_main, SCREEN, false, 475, 80, 100, 30);
	
	//Create Button (Command Line)
	CreateButtonMacro(m_main, CMD, false, 585, 80, 100, 30);
	
	//Create Button (CAPTURE)
	CreateButtonMacro(m_main, CAPTURE, false, 475, 115, 100, 30);
	
	//Create Button (OPEN)
	CreateButtonMacro(m_main, OPEN, false, 585, 115, 100, 30);
	
	//Create Button (HOTKEY)
	CreateButtonMacro(m_main, HOTKEY, false, 475, 150, 100, 30);
	
	//Create Button (FILTER)
	CreateButtonMacro(m_main, FILTER, false, 585, 150, 100, 30);
	
	//Create Button (MODULE)
	CreateButtonMacro(m_main, MODULE, false, 475, 185, 100, 30);
	
	//Create Button (STOP)
	CreateButtonMacro(m_main, STOP, false, 475, 220, 100, 30);
	
	//Create Button (RESUME)
	CreateButtonMacro(m_main, RESUME, false, 585, 220, 100, 30);

	//Create Button (MOVE)
	CreateButtonMacro(m_main, MOVE, true, 475, 255, 100, 30);

	//Create Button (CLIP)
	CreateButtonMacro(m_main, CLIP, true, 585, 255, 100, 30);

	//Create List-View
	Control_CreateListView(m_main, LIST_TOOLTIP, 10, 10, 450, 270, ID_LIST);
	Control_RefreshListView();
	
	//Get Registry (MOVE)
	RegGetValue(m_regkey, nullptr, L"MoveActive", RRF_RT_REG_BINARY, nullptr, &regval, &(size = sizeof(BYTE)));
	Hook_MoveHotkeyRegister(regval);
	
	//Get Registry (CLIP)
	RegGetValue(m_regkey, nullptr, L"CursorActive", RRF_RT_REG_BINARY, nullptr, &regval, &(size = sizeof(BYTE)));
	Hook_ClipHotkeyRegister(regval);

	//Show Window (Main)
	UpdateWindow(m_main);
	if (!wndHide) {
		ShowWindow(m_main, SW_SHOW);
	}
	
	LocalFree(cmdArgs);

	DiscordPresence_Initialize();
	DWORD relayEnabled = 0;
	DWORD relayEnabledSize = sizeof(relayEnabled);
	if (RegGetValueW(m_regset, nullptr, L"RelayEnabled", RRF_RT_REG_DWORD,
		nullptr, &relayEnabled, &relayEnabledSize) == ERROR_SUCCESS && relayEnabled == 1) {
		if (NotificationRelay_Start(m_main, NOTIFICATION_RELAY_TIMER)) {
			Menu_SetMenuState(TN_MENU_NOTIFICATION_RELAY, TRUE);
		} else {
			OutputDebugStringW(L"WindowProperty: could not restore mobile relay.\n");
		}
	}

	//Message Loop
	MSG msg = {};
	while (GetMessage(&msg, nullptr, 0, 0) > 0) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	DiscordPresence_Stop();
	KillTimer(m_main, NOTIFICATION_RELAY_TIMER);
	NotificationRelay_Stop();
	KillTimer(m_main, TRAY_RETRY_TIMER);
	DestroyMenu(me_menu);
	DeleteObject(m_font);
	RegCloseKey(m_regkey);
	RegCloseKey(m_regset);
	Menu_RemoveNotifyIcon();
	CoUninitialize();
	FreeLibrary(c_comctlModule);

	return 0;
}
