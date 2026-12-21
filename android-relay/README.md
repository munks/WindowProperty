# Android 알림 중계

Android 8.0 이상에서 지정한 앱의 알림을 WindowProperty 트레이에 표시합니다.

1. WindowProperty 트레이에서 **모바일 알림 중계**를 클릭해 수신을 켭니다. 체크 표시가 켜진 상태이며, 다시 클릭하면 수신을 끕니다. **모바일 알림 중계 설정...**에서 IPv4 주소와 키를 확인합니다. 수신기는 UDP 39245를 사용합니다.
2. 설정 창에서 휴대폰과 같은 LAN에 연결된 PC 어댑터의 IPv4 주소와 128자리 키를 확인합니다. 주소와 키는 각 읽기 전용 입력란에서 필요한 부분을 선택해 Ctrl+C로 복사할 수 있습니다.
3. android-relay/.build/Relay.apk를 Android에 설치합니다. 앱에서 PC의 IPv4와 키를 입력하고 **Save**를 누릅니다.
4. **Send test**를 눌러 Windows 토스트가 뜨는지 확인합니다. 배너가 내려간 뒤에는 **Win+N**으로 알림 센터에서 확인할 수 있습니다. 실제 앱 알림을 전달하려면 **Open notification access settings**에서 알림 접근을 허용합니다.

Relay를 시작하면 현재 사용자의 시작 메뉴에 **WindowProperty Mobile Relay** 바로 가기를 등록합니다. Windows **설정 → 시스템 → 알림**에서 이 앱의 알림 센터 표시를 켤 수 있습니다. 토스트를 클릭하면 Windows 알림 설정이 열립니다.

Windows 토스트에 표시된 패키지 이름을 트레이의 **모바일 알림 중계 설정...**의 제외 목록에 한 줄씩 넣고 **Save**를 누르면 이후 알림을 차단합니다. 다시 받으려면 해당 줄을 삭제하고 저장합니다. PC 목록은 정확한 패키지 이름으로 비교하며 재시작 후에도 유지됩니다.

Windows 방화벽에서 인바운드 트래픽을 차단한다면, `WindowProperty.exe`가 있는 폴더에서 관리자 PowerShell로 다음 명령을 실행합니다.

```powershell
New-NetFirewallRule -DisplayName 'WindowProperty LAN Notification Relay' -Direction Inbound -Action Allow -Protocol UDP -LocalPort 39245 -Profile Private -RemoteAddress LocalSubnet -Program (Resolve-Path .\WindowProperty.exe).Path
```

Android 앱을 다시 빌드하려면 Android SDK 플랫폼 35, 빌드 도구 36.0.0 및 JDK를 설치하고 이 폴더에서 `.\build.ps1`을 실행합니다. 결과물은 `.build\Relay.apk`에 생성됩니다. SDK와 JDK 경로는 `-Sdk`, `-Jdk`로 지정할 수 있습니다.

빌드 스크립트는 이 폴더의 `.build\debug.jks`를 사용합니다. 기존 APK와 서명 키가 다르면 Android가 업데이트 설치를 거부합니다.
