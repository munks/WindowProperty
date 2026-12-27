# Android 알림 중계

Android 8.0 이상 기기의 알림을 IPv4 UDP 39245로 Windows에 전송합니다.

## 연결

1. PC에서 WindowProperty 트레이의 **모바일 알림 중계**를 켭니다.
2. **모바일 알림 중계 설정…**에서 같은 LAN의 IPv4 주소와 키를 복사합니다.
3. `Relay.apk`를 설치하고 주소·키를 입력한 뒤 **Save**를 누릅니다.
4. **Send test**로 연결을 확인합니다.
5. **Open notification access settings**에서 Relay의 알림 접근을 허용합니다.

PC의 중계 상태는 다음 실행 때 복원됩니다. 알림 제목·본문·앱 이름이 토스트에 표시되고, 클릭하면 같은 Windows EXE가 세부 창을 엽니다. 세부 창은 내용에 맞춰 크기를 조절합니다.

같은 Android 알림의 갱신은 새 배너 없이 기존 토스트에 반영합니다. Android에서 알림이 제거되면 키 연결을 해제합니다. 그룹 요약은 전송하지 않습니다.

## 패키지 필터

PC 중계 설정의 제외 목록에 정확한 패키지명을 한 줄씩 입력합니다. 다시 받으려면 해당 줄을 삭제하고 저장합니다. 앱 이름 조회에 실패하면 패키지명이 표시됩니다. Debug 로그의 `app` 필드에서도 패키지명을 확인할 수 있습니다.

Android 앱은 모든 대상 알림을 PC로 보내며 필터 설정은 PC에 저장됩니다. 웹 URL을 별도 필드로 추출하는 기능은 없습니다.

## 방화벽

인바운드가 차단되어 있다면 EXE 폴더에서 관리자 PowerShell로 실행합니다.

```powershell
New-NetFirewallRule -DisplayName 'WindowProperty LAN Notification Relay' -Direction Inbound -Action Allow -Protocol UDP -LocalPort 39245 -Profile Private -RemoteAddress LocalSubnet -Program (Resolve-Path .\WindowProperty.exe).Path
```

## 빌드

Android SDK 플랫폼 36, 빌드 도구 37.0.0, JDK가 필요합니다.

```powershell
.\build.ps1
```

SDK와 JDK 경로는 `-Sdk`, `-Jdk`로 지정합니다. 결과는 `.build\Relay.apk`이며 같은 폴더의 `debug.jks`로 서명합니다. 기존 앱의 업데이트 설치를 위해 해당 키를 보관하세요. 다른 키로 서명하면 업데이트 설치가 거부될 수 있습니다.

잠금 중 전달 지연은 Android의 배터리·네트워크 정책에 영향을 받을 수 있습니다. 재부팅 후 첫 잠금 해제 전에는 일반 앱 저장소의 연결 설정을 읽을 수 없습니다.
