#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <bcrypt.h>
#include <wincrypt.h>
#include <shlobj.h>
#include <roapi.h>
#include <propkey.h>
#include <propsys.h>
#include <winrt/Windows.Data.Xml.Dom.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.UI.Notifications.h>
#include <winrt/Windows.Data.Json.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <cstdio>

#ifdef _DEBUG
#define RELAY_DEBUG(...) std::printf(__VA_ARGS__)
#else
#define RELAY_DEBUG(...) ((void)0)
#endif
#include <memory>
#include <string_view>
#include <sstream>
#include <vector>

#include "notification_relay.hpp"
#include "resource.h"

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "windowsapp.lib")
#pragma comment(lib, "runtimeobject.lib")

namespace {
	winrt::hstring CleanRelayText (winrt::hstring const& input) {
		std::wstring text(input);
		std::erase_if(text, [](wchar_t c) { return c == L'\u2068' || c == L'\u2069'; });
		return winrt::hstring(text);
	}

	struct RelayDetails {
		std::wstring appName;
		std::wstring text;
		HWND viewport = nullptr;
		int textHeight = 0;
		int viewHeight = 0;
		int scrollPosition = 0;
	};

	INT_PTR CALLBACK RelayDetailsProc (HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) {
		auto* details = reinterpret_cast<RelayDetails*>(GetWindowLongPtrW(dialog, DWLP_USER));
		if (message == WM_INITDIALOG) {
			details = reinterpret_cast<RelayDetails*>(lParam);
			SetWindowLongPtrW(dialog, DWLP_USER, lParam);
			SetWindowTextW(dialog, details->appName.c_str());
			const HWND label = GetDlgItem(dialog, ID_RELAY_DETAILS_TEXT);
			SetWindowTextW(label, details->text.c_str());
			const UINT dpi = GetDpiForWindow(dialog);
			const int gap = MulDiv(12, dpi, 96);
			const int buttonWidth = MulDiv(76, dpi, 96);
			const int buttonHeight = MulDiv(26, dpi, 96);
			MONITORINFO monitor{sizeof(monitor)};
			if (!GetMonitorInfoW(MonitorFromWindow(dialog, MONITOR_DEFAULTTONEAREST), &monitor)) return TRUE;
			const RECT& work = monitor.rcWork;
			RECT outer{}, client{};
			GetWindowRect(dialog, &outer);
			GetClientRect(dialog, &client);
			const int frameWidth = outer.right - outer.left - client.right;
			const int frameHeight = outer.bottom - outer.top - client.bottom;
			const int maxWidth = (std::max)(1, static_cast<int>(work.right - work.left) - gap * 4 - frameWidth);
			const int maxHeight = (std::max)(1, static_cast<int>(work.bottom - work.top) - gap * 4 - frameHeight);
			HDC dc = GetDC(label);
			if (!dc) return TRUE;
			const auto previous = SelectObject(dc, reinterpret_cast<HFONT>(SendMessageW(dialog, WM_GETFONT, 0, 0)));
			RECT natural{};
			DrawTextW(dc, details->text.c_str(), static_cast<int>(details->text.size()),
				&natural, DT_CALCRECT | DT_NOPREFIX | DT_EXPANDTABS);
			SIZE caption{};
			GetTextExtentPoint32W(dc, details->appName.c_str(),
				static_cast<int>(details->appName.size()), &caption);
			const int preferredWidth = (std::max)(natural.right + gap * 2, caption.cx + buttonWidth);
			const int width = (std::min)(maxWidth, (std::max)(MulDiv(220, dpi, 96),
				(std::min)(MulDiv(560, dpi, 96), preferredWidth)));
			const int textWidth = (std::max)(1, width - gap * 2);
			RECT measured{0, 0, textWidth, 0};
			DrawTextW(dc, details->text.c_str(), static_cast<int>(details->text.size()), &measured,
				DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EXPANDTABS);
			SelectObject(dc, previous);
			ReleaseDC(label, dc);
			details->textHeight = (std::max)(MulDiv(20, dpi, 96), static_cast<int>(measured.bottom) + gap / 2);
			details->viewHeight = (std::min)(details->textHeight, (std::max)(1, maxHeight - buttonHeight - gap * 3));
			const int height = details->viewHeight + buttonHeight + gap * 3;
			details->viewport = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN,
				gap, gap, textWidth, details->viewHeight, dialog, nullptr, GetModuleHandleW(nullptr), nullptr);
			if (details->viewport) {
				SetParent(label, details->viewport);
				MoveWindow(label, 0, 0, textWidth, details->textHeight, TRUE);
			}
			MoveWindow(GetDlgItem(dialog, IDCANCEL), width - gap - buttonWidth,
				gap * 2 + details->viewHeight, buttonWidth, buttonHeight, TRUE);
			SCROLLINFO scroll{sizeof(scroll), SIF_RANGE | SIF_PAGE | SIF_POS};
			scroll.nMax = details->textHeight - 1;
			scroll.nPage = details->viewHeight;
			SetScrollInfo(dialog, SB_VERT, &scroll, TRUE);
			const int windowWidth = width + frameWidth;
			const int windowHeight = height + frameHeight;
			SetWindowPos(dialog, nullptr, work.left + (work.right - work.left - windowWidth) / 2,
				work.top + (work.bottom - work.top - windowHeight) / 2,
				windowWidth, windowHeight, SWP_NOZORDER);
			return TRUE;
		}
		if (details && (message == WM_VSCROLL || message == WM_MOUSEWHEEL)) {
			int position = details->scrollPosition;
			const int line = MulDiv(24, GetDpiForWindow(dialog), 96);
			if (message == WM_MOUSEWHEEL) {
				position -= GET_WHEEL_DELTA_WPARAM(wParam) * line * 3 / WHEEL_DELTA;
			} else {
				switch (LOWORD(wParam)) {
					case SB_LINEUP: position -= line; break;
					case SB_LINEDOWN: position += line; break;
					case SB_PAGEUP: position -= details->viewHeight; break;
					case SB_PAGEDOWN: position += details->viewHeight; break;
					case SB_TOP: position = 0; break;
					case SB_BOTTOM: position = details->textHeight; break;
					case SB_THUMBTRACK: {
						SCROLLINFO scroll{sizeof(scroll), SIF_TRACKPOS};
						GetScrollInfo(dialog, SB_VERT, &scroll);
						position = scroll.nTrackPos;
						break;
					}
				}
			}
			details->scrollPosition = std::clamp(position, 0,
				(std::max)(0, details->textHeight - details->viewHeight));
			SetScrollPos(dialog, SB_VERT, details->scrollPosition, TRUE);
			SetWindowPos(GetDlgItem(details->viewport, ID_RELAY_DETAILS_TEXT), nullptr,
				0, -details->scrollPosition, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
			return TRUE;
		}
		if (message == WM_COMMAND && (LOWORD(wParam) == IDCANCEL || LOWORD(wParam) == IDOK)) {
			EndDialog(dialog, IDCANCEL);
			return TRUE;
		}
		return FALSE;
	}
	constexpr wchar_t filterKey[] = L"Software\\Duality\\WindowProperty";
	constexpr wchar_t filterValue[] = L"RelayExcludedPackages";
	std::wstring excludedPackages;

	struct RelaySettings {
		const wchar_t* addresses;
		const wchar_t* key;
	};

	INT_PTR CALLBACK RelaySettingsProc (HWND dialog, UINT message, WPARAM wParam, LPARAM lParam) {
		if (message == WM_INITDIALOG) {
			const auto& settings = *reinterpret_cast<const RelaySettings*>(lParam);
			SetDlgItemTextW(dialog, ID_RELAY_STATUS,
				NotificationRelay_IsRunning() ? L"Listening on UDP 39245" : L"Receiver off");
			SetDlgItemTextW(dialog, ID_RELAY_IP, settings.addresses);
			SetDlgItemTextW(dialog, ID_RELAY_KEY, settings.key);
			SendDlgItemMessageW(dialog, ID_RELAY_EXCLUDED, EM_SETLIMITTEXT, 4096, 0);
			SetDlgItemTextW(dialog, ID_RELAY_EXCLUDED, excludedPackages.c_str());
			return TRUE;
		}
		if (message != WM_COMMAND) return FALSE;
		switch (LOWORD(wParam)) {
			case IDOK: {
				wchar_t text[4097]{};
				const auto length = GetDlgItemTextW(dialog, ID_RELAY_EXCLUDED, text, ARRAYSIZE(text));
				if (RegSetKeyValueW(HKEY_CURRENT_USER, filterKey, filterValue, REG_SZ, text,
					(length + 1) * sizeof(wchar_t)) != ERROR_SUCCESS) {
					MessageBoxW(dialog, L"Could not save the package filter.", L"WindowProperty", MB_ICONERROR);
					return TRUE;
				}
				excludedPackages.assign(text, length);
				EndDialog(dialog, IDOK);
				return TRUE;
			}
			case IDCANCEL:
				EndDialog(dialog, IDCANCEL);
				return TRUE;
		}
		return FALSE;
	}

	void LoadRelayFilter () {
		wchar_t text[4097]{};
		DWORD size = sizeof(text);
		if (RegGetValueW(HKEY_CURRENT_USER, filterKey, filterValue, RRF_RT_REG_SZ,
			nullptr, text, &size) == ERROR_SUCCESS) {
			excludedPackages = text;
		}
	}
	constexpr unsigned short relayPort = 39245;
	constexpr uint64_t timestampWindow = 120000;
	using RelayKey = std::array<UCHAR, 64>;
	using Digest = std::array<UCHAR, 32>;

	SOCKET relaySocket = INVALID_SOCKET;
	bool relayWinsockStarted = false;
	bool relayApartmentStarted = false;
	RelayKey relayKey{};
	std::map<Digest, uint64_t> seen;

	bool LoadKey (RelayKey& key, bool create) {
		PWSTR localAppData = nullptr;
		if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &localAppData))) {
			CoTaskMemFree(localAppData);
			return false;
		}
		const auto folder = std::filesystem::path(localAppData) / L"LanNotificationRelay";
		CoTaskMemFree(localAppData);
		const auto path = folder / L"key.dat";
		std::ifstream file(path, std::ios::binary);
		if (file) {
			std::array<BYTE, 4096> bytes{};
			file.read(reinterpret_cast<char*>(bytes.data()), bytes.size());
			if (!file.eof() || file.bad() || file.gcount() == 0) {
				return false;
			}
			DATA_BLOB input{static_cast<DWORD>(file.gcount()), bytes.data()};
			DATA_BLOB output{};
			if (!CryptUnprotectData(&input, nullptr, nullptr, nullptr, nullptr,
				CRYPTPROTECT_UI_FORBIDDEN, &output)) {
				return false;
			}
			const bool valid = output.cbData == key.size();
			if (valid) {
				memcpy(key.data(), output.pbData, key.size());
			}
			SecureZeroMemory(output.pbData, output.cbData);
			LocalFree(output.pbData);
			return valid;
		}

		std::error_code error;
		if (!create || std::filesystem::exists(path, error) || error) {
			return false;
		}
		std::filesystem::create_directories(folder, error);
		if (error || BCryptGenRandom(nullptr, key.data(), static_cast<ULONG>(key.size()),
			BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0) {
			return false;
		}

		DATA_BLOB input{static_cast<DWORD>(key.size()), key.data()};
		DATA_BLOB output{};
		if (!CryptProtectData(&input, nullptr, nullptr, nullptr, nullptr,
			CRYPTPROTECT_UI_FORBIDDEN, &output)) {
			return false;
		}

		wchar_t temporary[MAX_PATH]{};
		bool saved = false;
		if (GetTempFileNameW(folder.c_str(), L"lnr", 0, temporary)) {
			HANDLE handle = CreateFileW(temporary, GENERIC_WRITE, 0, nullptr,
				TRUNCATE_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
			if (handle != INVALID_HANDLE_VALUE) {
				DWORD written = 0;
				saved = WriteFile(handle, output.pbData, output.cbData, &written, nullptr)
					&& written == output.cbData && FlushFileBuffers(handle);
				CloseHandle(handle);
				saved = saved && MoveFileExW(temporary, path.c_str(), MOVEFILE_WRITE_THROUGH);
			}
			if (!saved) {
				DeleteFileW(temporary);
			}
		}
		LocalFree(output.pbData);
		return saved || LoadKey(key, false);
	}

	constexpr wchar_t toastAppId[] = L"Duality.WindowProperty.MobileRelay";
	constexpr CLSID toastActivator{0x317e6f7d, 0xa75b, 0x4d9b,
		{0xb3, 0x1c, 0x43, 0x93, 0x1e, 0xda, 0x8b, 0x52}};
	winrt::Windows::UI::Notifications::ToastNotifier relayNotifier{nullptr};
	std::set<Digest> shownProgressToasts;
	std::map<Digest, winrt::hstring> toastLaunchUris;

	void RegisterRelayToast () {
		wchar_t executable[32768]{};
		const DWORD length = GetModuleFileNameW(nullptr, executable, ARRAYSIZE(executable));
		if (!length || length == ARRAYSIZE(executable)) {
			winrt::throw_last_error();
		}
		winrt::com_ptr<IShellLinkW> link;
		winrt::check_hresult(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
			IID_PPV_ARGS(link.put())));
		winrt::check_hresult(link->SetPath(executable));
		const auto directory = std::filesystem::path(executable).parent_path();
		winrt::check_hresult(link->SetWorkingDirectory(directory.c_str()));
		constexpr wchar_t protocolKey[] = L"Software\\Classes\\windowproperty-relay";
		const wchar_t protocolName[] = L"URL:WindowProperty relay";
		winrt::check_win32(RegSetKeyValueW(HKEY_CURRENT_USER, protocolKey, nullptr,
			REG_SZ, protocolName, sizeof(protocolName)));
		winrt::check_win32(RegSetKeyValueW(HKEY_CURRENT_USER, protocolKey, L"URL Protocol",
			REG_SZ, L"", sizeof(wchar_t)));
		const auto command = std::wstring(L"\"") + executable + L"\" --relay-details \"%1\"";
		winrt::check_win32(RegSetKeyValueW(HKEY_CURRENT_USER,
			L"Software\\Classes\\windowproperty-relay\\shell\\open\\command", nullptr,
			REG_SZ, command.c_str(), static_cast<DWORD>((command.size() + 1) * sizeof(wchar_t))));

		auto properties = link.as<IPropertyStore>();
		PROPVARIANT property{};
		property.vt = VT_LPWSTR;
		property.pwszVal = const_cast<wchar_t*>(toastAppId);
		winrt::check_hresult(properties->SetValue(PKEY_AppUserModel_ID, property));
		// Protocol activation uses a shortcut CLSID without a COM server.
		property.vt = VT_CLSID;
		property.puuid = const_cast<CLSID*>(&toastActivator);
		winrt::check_hresult(properties->SetValue(PKEY_AppUserModel_ToastActivatorCLSID, property));
		winrt::check_hresult(properties->Commit());

		PWSTR programs = nullptr;
		const HRESULT folderResult = SHGetKnownFolderPath(FOLDERID_Programs, 0, nullptr, &programs);
		std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> folder(programs, CoTaskMemFree);
		winrt::check_hresult(folderResult);
		const auto shortcut = std::filesystem::path(folder.get()) / L"WindowProperty Mobile Relay.lnk";
		winrt::check_hresult(link.as<IPersistFile>()->Save(shortcut.c_str(), TRUE));
		relayNotifier = winrt::Windows::UI::Notifications::ToastNotificationManager::CreateToastNotifier(toastAppId);
	}

	void ShowRelayToast (winrt::hstring const& app, winrt::hstring const& appName, winrt::hstring const& title,
		winrt::hstring const& body, winrt::hstring const& notificationKey) {
		using namespace winrt::Windows::UI::Notifications;
		winrt::Windows::Data::Json::JsonObject details;
		details.Insert(L"app", winrt::Windows::Data::Json::JsonValue::CreateStringValue(app));
		details.Insert(L"appName", winrt::Windows::Data::Json::JsonValue::CreateStringValue(appName));
		details.Insert(L"title", winrt::Windows::Data::Json::JsonValue::CreateStringValue(title));
		details.Insert(L"body", winrt::Windows::Data::Json::JsonValue::CreateStringValue(body));
		const auto launch = winrt::hstring(std::wstring(L"windowproperty-relay:") +
			winrt::Windows::Foundation::Uri::EscapeComponent(details.Stringify()).c_str());
		RELAY_DEBUG("[Relay] Launch URI: %s\n", winrt::to_string(launch).c_str());
		const auto& heading = title.empty() ? appName : title;
		constexpr wchar_t group[] = L"RelayProgress";
		Digest hash{};
		wchar_t tag[65]{};
		NotificationData update{nullptr};
		bool restoreSilently = false;
		if (!notificationKey.empty()) {
			winrt::check_hresult(HRESULT_FROM_NT(BCryptHash(BCRYPT_SHA256_ALG_HANDLE,
				nullptr, 0, reinterpret_cast<PUCHAR>(const_cast<wchar_t*>(notificationKey.c_str())),
				notificationKey.size() * sizeof(wchar_t), hash.data(), static_cast<ULONG>(hash.size()))));
			constexpr wchar_t hex[] = L"0123456789abcdef";
			for (size_t i = 0; i < hash.size(); ++i) {
				tag[i * 2] = hex[hash[i] >> 4];
				tag[i * 2 + 1] = hex[hash[i] & 15];
			}
			update = NotificationData();
			update.Values().Insert(L"relayTitle", heading);
			update.Values().Insert(L"relayBody", body);
			if (shownProgressToasts.contains(hash)) {
				if (toastLaunchUris[hash] == launch) {
					const auto result = relayNotifier.Update(update, tag, group);
					RELAY_DEBUG("[Relay] Update tag=%s group=RelayProgress result=%d\n",
						winrt::to_string(tag).c_str(), static_cast<int>(result));
					if (result != NotificationUpdateResult::NotificationNotFound) return;
				}
				restoreSilently = true;
			}
		}

		winrt::Windows::Data::Xml::Dom::XmlDocument xml;
		xml.LoadXml(LR"(<toast activationType="protocol"><visual><binding template="ToastGeneric"><text/><text/><text/></binding></visual></toast>)");
		xml.DocumentElement().SetAttribute(L"launch", launch);
		const auto nodes = xml.GetElementsByTagName(L"text");
		nodes.Item(0).AppendChild(xml.CreateTextNode(update ? winrt::hstring(L"{relayTitle}") : heading));
		nodes.Item(1).AppendChild(xml.CreateTextNode(update ? winrt::hstring(L"{relayBody}") : body));
		nodes.Item(2).AppendChild(xml.CreateTextNode(appName));
		ToastNotification toast(xml);
		toast.SuppressPopup(restoreSilently);
		if (update) {
			toast.Group(group);
			toast.Tag(tag);
			toast.Data(update);
		}
		relayNotifier.Show(toast);
		RELAY_DEBUG("[Relay] Show tag=%s suppressPopup=%d XML=%s\n",
			winrt::to_string(tag).c_str(), restoreSilently,
			winrt::to_string(xml.GetXml()).c_str());
		if (update) {
			shownProgressToasts.insert(hash);
			toastLaunchUris[hash] = launch;
		}
	}

	void ReceivePacket (UCHAR* packet, int size) {
		const int signedSize = size - 32;
		if (size < 73 || packet[0] != 1 || (signedSize - 25) % 16 != 0) {
			return;
		}
		Digest digest{};
		if (BCryptHash(BCRYPT_HMAC_SHA256_ALG_HANDLE, relayKey.data() + 32, 32,
			packet, signedSize, digest.data(), static_cast<ULONG>(digest.size())) < 0) {
			return;
		}

		unsigned difference = 0;
		for (size_t i = 0; i < digest.size(); ++i) {
			difference |= digest[i] ^ packet[signedSize + i];
		}
		if (difference) {
			return;
		}

		uint64_t timestamp = 0;
		for (int i = 1; i <= 8; ++i) {
			timestamp = (timestamp << 8) | packet[i];
		}
		const auto now = static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::system_clock::now().time_since_epoch()).count());
		if (timestamp < now - timestampWindow || timestamp > now + timestampWindow) {
			return;
		}
		std::erase_if(seen, [now](const auto& entry) {
			return entry.second < now - timestampWindow;
		});
		if (seen.contains(digest) || seen.size() >= 8192) {
			return;
		}

		BCRYPT_KEY_HANDLE aesKey = nullptr;
		if (BCryptGenerateSymmetricKey(BCRYPT_AES_CBC_ALG_HANDLE, &aesKey, nullptr, 0,
			relayKey.data(), 32, 0) < 0) {
			return;
		}
		std::array<UCHAR, 8192> plaintext{};
		ULONG plaintextSize = 0;
		const NTSTATUS status = BCryptDecrypt(aesKey, packet + 25, signedSize - 25, nullptr,
			packet + 9, 16, plaintext.data(), static_cast<ULONG>(plaintext.size()),
			&plaintextSize, BCRYPT_BLOCK_PADDING);
		BCryptDestroyKey(aesKey);
		if (status < 0) {
			return;
		}
		try {
			const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
				reinterpret_cast<const char*>(plaintext.data()), plaintextSize, nullptr, 0);
			if (!length) {
				return;
			}
			std::wstring json(length, L'\0');
			if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
				reinterpret_cast<const char*>(plaintext.data()), plaintextSize, json.data(), length)) {
				return;
			}
			winrt::Windows::Data::Json::JsonObject data{nullptr};
			if (!winrt::Windows::Data::Json::JsonObject::TryParse(winrt::hstring(json), data)) {
				return;
			}
			const auto app = data.GetNamedString(L"app");
			auto appName = CleanRelayText(data.GetNamedString(L"appName", app));
			if (appName.empty()) appName = app;
			RELAY_DEBUG("[Relay] App name: %s\n", winrt::to_string(appName).c_str());
			const auto title = CleanRelayText(data.GetNamedString(L"title"));
			const auto body = CleanRelayText(data.GetNamedString(L"body"));
			const auto notificationKey = data.GetNamedString(L"notificationKey", L"");
			RELAY_DEBUG("[Relay] Received app=%s\ntitle=%s\nbody=%s\nnotificationKey=%s\n",
				winrt::to_string(app).c_str(), winrt::to_string(title).c_str(),
				winrt::to_string(body).c_str(), winrt::to_string(notificationKey).c_str());

			seen.emplace(digest, timestamp);
			std::wistringstream packages(excludedPackages);
			for (std::wstring package; packages >> package;) {
				if (std::wstring_view(package) == std::wstring_view(app)) {
					RELAY_DEBUG("[Relay] Excluded package: %s\n", winrt::to_string(app).c_str());
					return;
				}
			}
			ShowRelayToast(app, appName, title, body, notificationKey);
		} catch (const winrt::hresult_error& error) {
			(void)error;
			RELAY_DEBUG("[Relay] Error HRESULT=0x%08lX message=%s\n",
				static_cast<unsigned long>(error.code().value), winrt::to_string(error.message()).c_str());
			// Invalid notification data or Windows toast delivery failure.
		}
	}
}

void NotificationRelay_ShowDetails (HWND hwnd, const wchar_t* uri) {
	try {
		constexpr std::wstring_view prefix = L"windowproperty-relay:";
		const std::wstring_view input(uri);
		if (!input.starts_with(prefix) || input.size() > 65535) return;
		auto data = winrt::Windows::Data::Json::JsonObject::Parse(
			winrt::Windows::Foundation::Uri::UnescapeComponent(input.substr(prefix.size())));
		RelayDetails details;
		const auto package = CleanRelayText(data.GetNamedString(L"app", L""));
		auto appName = CleanRelayText(data.GetNamedString(L"appName", package));
		if (appName.empty()) appName = package;
		details.appName = std::wstring(appName);
		const auto title = CleanRelayText(data.GetNamedString(L"title", L""));
		const auto body = CleanRelayText(data.GetNamedString(L"body", L""));
		const std::wstring content = std::wstring(title) + L"\n\n" + body.c_str();
		for (size_t i = 0; i < content.size(); ++i) {
			if (content[i] == L'\n' && (i == 0 || content[i - 1] != L'\r')) details.text += L'\r';
			details.text += content[i];
		}
		DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(ID_DLG_RELAY_DETAILS),
			hwnd, RelayDetailsProc, reinterpret_cast<LPARAM>(&details));
	} catch (const winrt::hresult_error&) {
		MessageBoxW(hwnd, L"Could not read notification details.", L"WindowProperty", MB_ICONERROR);
	}
}

void NotificationRelay_ShowSettings (HWND hwnd) {
	RelayKey key = relayKey;
	const bool loaded = relaySocket != INVALID_SOCKET || LoadKey(key, true);
	if (!loaded) {
		SecureZeroMemory(key.data(), key.size());
		MessageBoxW(hwnd, L"Could not load or create the notification relay key.",
			L"WindowProperty", MB_OK | MB_ICONERROR);
		return;
	}

	constexpr wchar_t hex[] = L"0123456789ABCDEF";
	wchar_t text[129]{};
	for (size_t i = 0; i < key.size(); ++i) {
		text[i * 2] = hex[key[i] >> 4];
		text[i * 2 + 1] = hex[key[i] & 15];
	}
	SecureZeroMemory(key.data(), key.size());
	std::wstring addresses;
	ULONG size = 15000;
	std::vector<BYTE> adapters(size);
	const ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
	ULONG result = GetAdaptersAddresses(AF_INET, flags, nullptr,
		reinterpret_cast<IP_ADAPTER_ADDRESSES*>(adapters.data()), &size);
	if (result == ERROR_BUFFER_OVERFLOW) {
		adapters.resize(size);
		result = GetAdaptersAddresses(AF_INET, flags, nullptr,
			reinterpret_cast<IP_ADAPTER_ADDRESSES*>(adapters.data()), &size);
	}
	bool hasAddress = false;
	if (result == NO_ERROR) {
		for (auto* adapter = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(adapters.data());
			adapter; adapter = adapter->Next) {
			if (adapter->OperStatus != IfOperStatusUp || adapter->IfType == IF_TYPE_SOFTWARE_LOOPBACK) {
				continue;
			}
			for (auto* item = adapter->FirstUnicastAddress; item; item = item->Next) {
				if (!item->Address.lpSockaddr || item->Address.lpSockaddr->sa_family != AF_INET ||
					item->DadState != IpDadStatePreferred) {
					continue;
				}
				const auto* address = reinterpret_cast<const sockaddr_in*>(item->Address.lpSockaddr);
				wchar_t ipv4[INET_ADDRSTRLEN]{};
				if (InetNtopW(AF_INET, &address->sin_addr, ipv4, ARRAYSIZE(ipv4))) {
					addresses += ipv4;
					addresses += L"\r\n";
					hasAddress = true;
				}
			}
		}
	}
	if (!hasAddress) {
		addresses = L"No active IPv4 address found.";
	}
	LoadRelayFilter();
	const RelaySettings settings{addresses.c_str(), text};
	DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(ID_DLG_RELAY_FILTER),
		hwnd, RelaySettingsProc, reinterpret_cast<LPARAM>(&settings));
	SecureZeroMemory(text, sizeof(text));
}

bool NotificationRelay_IsRunning () {
	return relaySocket != INVALID_SOCKET;
}

bool NotificationRelay_Start (HWND hwnd, UINT_PTR timerId) {
	if (relaySocket != INVALID_SOCKET) {
		return true;
	}
	LoadRelayFilter();
	if (!LoadKey(relayKey, true)) {
		NotificationRelay_Stop();
		return false;
	}
	sockaddr_in address{};
	address.sin_family = AF_INET;
	address.sin_port = htons(relayPort);
	address.sin_addr.s_addr = INADDR_ANY;

	WSADATA winsock{};
	if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
		NotificationRelay_Stop();
		return false;
	}
	relayWinsockStarted = true;
	HRESULT apartment = RoInitialize(RO_INIT_MULTITHREADED);
	if (apartment == RPC_E_CHANGED_MODE) {
		apartment = RoInitialize(RO_INIT_SINGLETHREADED);
	}
	if (FAILED(apartment)) {
		NotificationRelay_Stop();
		return false;
	}
	relayApartmentStarted = true;
	try {
		RegisterRelayToast();
	} catch (const winrt::hresult_error& error) {
		OutputDebugStringW(error.message().c_str());
		NotificationRelay_Stop();
		return false;
	}
	relaySocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
	const BOOL exclusive = TRUE;
	u_long nonblocking = 1;
	if (relaySocket == INVALID_SOCKET ||
		setsockopt(relaySocket, SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
			reinterpret_cast<const char*>(&exclusive), sizeof(exclusive)) == SOCKET_ERROR ||
		bind(relaySocket, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR ||
		ioctlsocket(relaySocket, FIONBIO, &nonblocking) == SOCKET_ERROR ||
		!SetTimer(hwnd, timerId, 250, nullptr)) {
		NotificationRelay_Stop();
		return false;
	}
	return true;
}

void NotificationRelay_Poll (HWND) {
	if (relaySocket == INVALID_SOCKET) {
		return;
	}
	std::array<UCHAR, 8192> packet{};
	for (int i = 0; i < 16; ++i) {
		const int size = recv(relaySocket, reinterpret_cast<char*>(packet.data()),
			static_cast<int>(packet.size()), 0);
		if (size == SOCKET_ERROR && WSAGetLastError() == WSAEWOULDBLOCK) {
			break;
		}
		if (size > 0) {
			ReceivePacket(packet.data(), size);
		}
	}
}

void NotificationRelay_Stop () {
	relayNotifier = nullptr;
	if (relaySocket != INVALID_SOCKET) {
		closesocket(relaySocket);
		relaySocket = INVALID_SOCKET;
	}
	if (relayWinsockStarted) {
		WSACleanup();
		relayWinsockStarted = false;
	}
	if (relayApartmentStarted) {
		RoUninitialize();
		relayApartmentStarted = false;
	}
	SecureZeroMemory(relayKey.data(), relayKey.size());
	seen.clear();
	shownProgressToasts.clear();
	toastLaunchUris.clear();
}
