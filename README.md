# WindowProperty

Windows 창과 프로세스의 속성·입력 동작을 조정하는 Win32 도구입니다. Android 알림을 PC로 중계하고 Windows 알림 센터와 세부 창에서 확인할 수 있습니다.

## 설치와 실행

[최신 릴리즈](https://github.com/munks/WindowProperty/releases/latest)에서 Windows ZIP을 내려받아 압축을 풉니다. EXE와 DLL은 같은 폴더에 둡니다.

- 일반 실행은 관리자 권한을 확인하고 필요하면 UAC를 통해 같은 EXE를 다시 실행합니다.
- 토스트 클릭의 `--relay-details` 경로는 일반 권한으로 알림 세부 창을 엽니다.
- 창을 닫으면 트레이에 숨겨집니다. 왼쪽 클릭으로 복원하고 오른쪽 클릭 메뉴에서 종료합니다.
- `-hide` 인자는 메인 창을 숨긴 상태로 시작합니다.

## 주요 기능

| 기능 | 동작 |
| --- | --- |
| 창 관리 | 스타일·확장 스타일·제목·투명도 변경, 전체 화면 전환 |
| 프로세스 조회 | 실행 파일 폴더와 모듈 목록 확인 |
| 입력 제어 | F3 창 이동, F4 커서 제한. 핫키·창 목록 필터 설정 |
| 스레드 제어 | 선택한 창의 UI 스레드 일시 중지·재개 |
| DLL 주입 | 커맨드라인 확인, 캡처 허용·차단 변경 |
| 자동 실행 | 작업 스케줄러 로그온 작업 등록·해제 |
| 경로 복사 | 사용자별 탐색기 우클릭 메뉴에서 전체 경로 복사 |
| Discord 활동 | 이름·활동 유형·상태·이미지·버튼·파티·경과 시간 설정 |
| 모바일 알림 | Android 알림을 Windows 토스트와 세부 창으로 표시 |

런타임 체크 기능은 제거되었습니다. 기존 탐색기 런타임 체크 메뉴는 다음 일반 실행 때 정리합니다. 과거 기록 파일과 누적 기록 데이터는 보존합니다.

## Android 알림 중계

1. Android 8.0 이상 기기에 릴리즈의 `Relay.apk`를 설치합니다.
2. PC 트레이에서 **모바일 알림 중계**를 켭니다. 상태는 레지스트리에 저장되며 다음 실행 때 복원됩니다.
3. **모바일 알림 중계 설정…**에서 PC의 LAN IPv4 주소와 128자리 키를 복사합니다. 각각 읽기 전용 입력란입니다.
4. Android 앱에 주소와 키를 입력하고 **Save → Send test**로 연결을 확인합니다.
5. **Open notification access settings**에서 Relay의 알림 접근을 허용합니다.

PC의 IPv4 UDP 39245에 도달할 수 있는 LAN이 필요합니다. [Android 안내](android-relay/README.md)에 방화벽과 빌드 절차가 있습니다.

### 표시와 필터

- 앱 이름을 토스트와 세부 창 제목에 표시합니다. 이름 조회 실패·구버전 APK는 패키지명을 사용합니다.
- 제목·본문의 FSI(`U+2068`)와 PDI(`U+2069`)를 제거합니다.
- 토스트 클릭 시 같은 EXE가 제목과 본문을 일반 텍스트로 표시합니다. 창 크기는 내용에 맞춰 조절하고 화면보다 긴 내용은 스크롤합니다.
- 같은 Android 알림 키는 최초 수신만 배너를 띄우고 이후 갱신은 조용히 반영합니다. PC에서 지운 항목은 다음 갱신 때 알림 센터에 조용히 다시 표시합니다.
- Android에서 제거 후 재게시된 알림은 새 알림으로 처리합니다.
- PC 설정의 제외 목록은 정확한 패키지명을 한 줄씩 입력합니다. 앱 이름이나 와일드카드로 비교하지 않습니다.
- Android 앱에는 패키지 필터가 없습니다. 그룹 요약을 제외한 알림을 보내며 제목은 120, 본문은 400 코드 포인트까지 전송합니다.
- 웹 URL 별도 추출·전송·열기 기능은 제거되었습니다.

### 저장 위치

| 항목 | 위치 |
| --- | --- |
| 일반 설정 | `HKCU\Software\Duality\WindowProperty` |
| 중계 상태 | 위 경로의 `Settings\RelayEnabled` DWORD |
| 제외 목록 | 위 경로의 `RelayExcludedPackages` 문자열 |
| 공유 키 | `%LOCALAPPDATA%\LanNotificationRelay\key.dat`, 사용자별 DPAPI 보호 |
| 토스트 클릭 | `HKCU\Software\Classes\windowproperty-relay` |
| 토스트 바로 가기 | 사용자 시작 메뉴의 `WindowProperty Mobile Relay.lnk` |

## Discord 활동

트레이 설정에서 표시 이름, 상태, 이미지, 최대 두 개의 HTTP/HTTPS 링크 버튼, 파티 인원과 경과 시간을 설정합니다. 빈 이름은 Discord 앱 이름을 사용합니다. 현재 구현은 로컬 Discord RPC 통신을 사용합니다.

## 빌드

Visual Studio C++ 데스크톱 개발, v145 도구 집합과 Windows SDK가 필요합니다.

```powershell
MSBuild.exe WindowProperty.sln /p:Configuration=Release /p:Platform=x64 /p:PostBuildEventUseInBuild=false /m:1
MSBuild.exe WindowProperty.sln /p:Configuration=Release /p:Platform=x86 /p:PostBuildEventUseInBuild=false /m:1
```

출력은 `bin`입니다. 메인 EXE 이름은 양쪽 플랫폼에서 같으므로 각각 복사해 패키징합니다. 대상 프로세스의 비트 수에 맞춰 주입하려면 x86·x64 주입 EXE와 DLL을 함께 배포합니다. 경로 복사 DLL은 PC 아키텍처에 맞는 것을 사용합니다.

기존 빌드 후 이벤트는 인증서 서명·타임스탬프를 요청합니다. 위 명령은 이를 생략합니다. 서명할 인증서가 있으면 생략 옵션을 빼세요.

Android 빌드는 SDK 플랫폼 36, 빌드 도구 37.0.0과 JDK를 사용합니다.

```powershell
.\android-relay\build.ps1
```

출력은 `android-relay\.build\Relay.apk`입니다. 업데이트 설치에 같은 서명이 필요하므로 `.build\debug.jks`를 보관하세요.

`_DEBUG` 빌드는 수신 필드, 앱 이름, 토스트 처리 결과와 XML을 `printf`로 출력합니다. 실제 휴대폰 전달, 세부 창 배치와 UAC 동작은 사용자 환경에서 확인해야 합니다.
