# WindowProperty 코드 카탈로그

현재 소스의 진입점과 모듈 책임을 정리합니다. 공개 함수 선언은 `main/include/*.hpp`에 있습니다.

## 프로젝트

| 프로젝트 | 소스 | 역할 |
| --- | --- | --- |
| main | `main/` | 메인 EXE, 트레이, Discord, 모바일 알림 수신·표시 |
| dllinjector | `dllinjector/main.cpp` | 대상 프로세스에 DLL 로드 |
| dll | `dll/dllmain.cpp` | 대상 내부의 커맨드라인 조회·캡처 속성 변경 |
| copypath | `copypath/` | 탐색기 경로 복사 COM 명령 |
| Android Relay | `android-relay/` | 알림 리스너와 PC 연결 설정 |

## 진입점과 실행 흐름

1. `wWinMain`이 인자를 분리합니다. `--relay-details <URI>`는 일반 권한에서 세부 창을 표시하고 종료합니다.
2. 그 외 실행은 `TokenElevation`을 확인하고 미승격이면 `runas`로 같은 EXE와 원래 인자를 실행합니다.
3. 중복 실행 확인, 기존 런타임 체크 메뉴 정리, 레지스트리·UI 초기화를 수행합니다.
4. 저장된 Discord·Relay 상태를 복원하고 메시지 루프를 실행합니다.
5. 종료 시 네트워크, 트레이, Discord와 UI 자원을 정리합니다.

메인 EXE 매니페스트는 `asInvoker`입니다. 실행 경로 버퍼는 `std::vector<wchar_t>`로 힙에 할당합니다.

## Windows 모듈

| 파일 | 주요 함수 | 책임 |
| --- | --- | --- |
| `main.cpp` | `wWinMain`, `MainProc` | 권한·명령행 분기, 메인 창, 버튼·핫키·타이머 |
| `main.cpp` | `Main_VersionCheck`, `Main_DeleteRegistryVer0/1` | 이전 설정 마이그레이션 |
| `main.cpp` | `Main_IsWindowResponsive` | 시간 제한을 둔 대상 창 응답 확인 |
| `main.cpp` | `Main_StartTrayIconRegistration`, `Main_RetryTrayIconRegistration` | Explorer 시작·재시작 시 트레이 등록 |
| `menu.cpp` | `Menu_MakeMenu`, `Menu_ExecuteNotifyEvent` | 트레이 메뉴와 Relay 상태 저장 |
| `menu.cpp` | `Menu_TaskSchedulerInit`, `Menu_SetStartup` | 자동 실행 작업 조회·등록·해제 |
| `menu.cpp` | `Menu_AddNotifyIcon/RemoveNotifyIcon/InfoNotifyIcon` | 트레이 아이콘과 도구 안내 풍선 |
| `menu.cpp` | 경로 복사 등록 보조 함수 | HKCU 탐색기 메뉴·COM 등록 |
| `process.cpp` | `Process_WindowPropChange/WindowCaptionChange/WindowOpacityChange/WindowFullScreenChange` | 창 속성·제목·투명도·전체 화면 |
| `process.cpp` | `Process_WindowsDLLHook`, `ExecuteFromAbsolutePath` | 최소 권한 비트 수 조회와 주입 도구 승격 실행 |
| `process.cpp` | `Process_OpenDirectory`, `Process_EnumModule` | 실행 폴더·모듈 조회 |
| `process.cpp` | `Process_WindowMainThread` | UI 스레드 일시 중지·재개 |
| `process.cpp`, `dlgfunction.cpp` | `Process_ChangeHotkey/ChangeFilter`, `DlgFunction_*` | 속성·필터·핫키 대화상자 |
| `control.cpp` | `Control_InitDLL`, `Control_Create*`, `Control_RefreshListView` | 컨트롤·창 목록 |
| `hook.cpp` | `Hook_MoveHotkeyRegister/ClipHotkeyRegister/MouseHook/ClipCursor` | 입력 핫키·마우스 제어 |
| `list.cpp`, `log.cpp` | `List_*`, `Log_*` | 텍스트 목록과 작업 로그 |
| `util.cpp`, `vk.cpp`, `debug.cpp` | `Util_*`, `VirtualKeyCodeText`, `Debug_*` | 오류·설정·키 이름·디버그 출력 |
| `discord_presence.cpp` | `DiscordPresence_Initialize/Start/Stop/ShowSettings` | Discord 설정·로컬 RPC |

## 알림 중계 — main/notification_relay.cpp

| 함수·상태 | 동작 |
| --- | --- |
| `NotificationRelay_Start` | 키·필터 로드, WinRT·Winsock 준비, IPv4 UDP 39245 바인딩과 250ms 타이머 |
| `NotificationRelay_Poll` | 비차단 소켓에서 한 번에 최대 16개 패킷 처리 |
| `ReceivePacket` | 길이·버전·HMAC·시간·중복 검사 후 복호화와 JSON 파싱 |
| `LoadKey` | 사용자별 DPAPI 키 파일 읽기·최초 생성 |
| `CleanRelayText` | FSI·PDI 제거 |
| `LoadRelayFilter`, `RelaySettingsProc` | 제외 목록 읽기·저장 |
| `NotificationRelay_ShowSettings` | IPv4·키 읽기 전용 입력란과 제외 목록 |
| `RegisterRelayToast` | 시작 메뉴 바로 가기, AUMID, 클릭 프로토콜 등록 |
| `ShowRelayToast` | 앱 이름, 클릭 데이터, Tag·Group 기반 갱신·조용한 재표시 |
| `NotificationRelay_ShowDetails` | 클릭 URI의 JSON 파싱과 세부 창 표시 |
| `RelayDetailsProc` | 텍스트 측정, 가변 창 크기, 본문 스크롤·닫기 |
| `NotificationRelay_Stop` | 소켓·WinRT·Winsock 종료, 중복·토스트 추적 상태 정리 |
| `seen` | 최근 인증 패킷 중복 방지 |
| `shownProgressToasts`, `toastLaunchUris` | 최초 표시와 마지막 클릭 정보. 일반 알림에도 적용 |
| `RelayDetails`, `RelaySettings` | 세부 창 레이아웃과 설정 창 데이터 |

토스트의 `windowproperty-relay:` 프로토콜에는 세부 JSON이 인코딩됩니다. 등록 명령은 같은 EXE의 `--relay-details "%1"`입니다. 웹 URL 별도 필드는 없습니다.

## Android — android-relay

| 파일·함수 | 동작 |
| --- | --- |
| `Relay.onNotificationPosted` | 그룹 요약 제외, 패키지·제목·본문 추출, Android 키별 UUID 연결 |
| `Relay.onNotificationRemoved` | 제거된 키와 UUID 연결 해제 |
| `Relay.clip` | FSI·PDI 제거와 코드 포인트 수 제한 |
| `Relay.enqueue` | 앱 이름 조회, 작업 큐, 암호화·인증과 UDP 유니캐스트 |
| `SettingsActivity` | PC IPv4·키 저장, 테스트, Android 알림 접근 설정 |
| `build.ps1` | Java·DEX·APK 생성, 정렬·서명·검증 |

JSON 필드는 `app`(패키지), `appName`, `title`, `body`, `notificationKey`입니다. Windows는 앱 이름이 없거나 비어 있으면 패키지명으로 표시하며 제외 필터는 `app`을 정확히 비교합니다. 테스트 알림 키는 비어 있습니다.

패킷은 버전 1바이트, Unix 밀리초 8바이트, IV 16바이트, 암호문, HMAC 32바이트입니다. 공유 키 앞 32바이트는 AES-256-CBC, 뒤 32바이트는 HMAC-SHA256에 사용합니다. 수신기는 ±120초와 최대 8192바이트를 검사합니다.

## 보조 모듈과 저장 위치

| 위치 | 내용 |
| --- | --- |
| `dllinjector/main.cpp` | `SetTokenPrivileges`, `ProcessCommandLine`, `AttachDLL` |
| `dll/dllmain.cpp` | `DllMain`, `TypeCheck`, `CommandLine`, `CaptureAffinity` |
| `copypath/CopyPath.cpp`, `Clipboard.hpp` | 선택한 파일 경로의 COM 명령·클립보드 처리 |
| `main/include/TextDefinition*.h` | 한국어·영어 UI 문자열 |
| `main/resource.rc`, `include/resource.h` | 대화상자와 컨트롤 ID |
| `HKCU\Software\Duality\WindowProperty` | 일반 설정과 `RelayExcludedPackages` |
| 위 경로의 `Settings\RelayEnabled` | 중계 상태 DWORD |
| `%LOCALAPPDATA%\LanNotificationRelay\key.dat` | DPAPI 보호 공유 키 |

런타임 체크의 `thread.cpp`·`thread.hpp`, 기록 스레드, 실행 시간 표시와 관련 메뉴·인자는 제거되었습니다. 세부 창은 메인 EXE가 처리합니다.
