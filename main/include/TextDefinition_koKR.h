#pragma once

//Window Main
#define WINDOW_MAIN_NAME			L"DualityFrame_Property"
#define WINDOW_MAIN_CAPTION			L"Process"

//Window Log
#define WINDOW_LOG_NAME				L"DualityFrame_Property_Log"
#define WINDOW_LOG_CAPTION			L"Log"

//Window Hotkey
#define WINDOW_HOTKEY_NAME			L"DualityFrame_Property_Hotkey"
#define WINDOW_HOTKEY_CAPTION		L"Hotkey"

//Window List
#define WINDOW_LIST_NAME			L"DualityFrame_Property_List"
#define WINDOW_LIST_CAPTION			L"List"

//ID_BUTTON_PROP
#define BUTTON_PROP_CAPTION			L"속성"
#define BUTTON_PROP_TOOLTIP			L"창의 속성 변경"

//ID_BUTTON_NAME
#define BUTTON_NAME_CAPTION			L"이름 변경"
#define BUTTON_NAME_TOOLTIP			L"창의 제목 표시줄 변경"

//ID_BUTTON_SCREEN
#define BUTTON_SCREEN_CAPTION		L"전체 화면"
#define BUTTON_SCREEN_TOOLTIP		L"창을 전체 화면으로 변경"

//ID_BUTTON_CMD
#define BUTTON_CMD_CAPTION			L"커맨드 라인"
#define BUTTON_CMD_TOOLTIP			L"프로세스의 명령줄 매개변수 확인 (dllinjector 필요)"

//ID_BUTtON_OPACITY
#define BUTTON_OPACITY_CAPTION		L"불투명도 변경"
#define BUTTON_OPACITY_TOOLTIP		L"창의 불투명도 설정"

//ID_BUTTON_MOVE
#define BUTTON_MOVE_CAPTION			L"이동 활성화"
#define BUTTON_MOVE_TOOLTIP			L"창 이동 후킹 활성화/비활성화"

//ID_BUTTON_OPEN
#define BUTTON_OPEN_CAPTION			L"폴더 열기"
#define BUTTON_OPEN_TOOLTIP			L"실행 파일 경로 열기"

//ID_BUTTON_CAPTURE
#define BUTTON_CAPTURE_CAPTION		L"캡쳐 포함"
#define BUTTON_CAPTURE_CAPTION_2	L"캡쳐 제외"
#define BUTTON_CAPTURE_TOOLTIP		L"창을 캡쳐 화면에서 제외/포함 (dllinjector 필요)"

//ID_BUTTON_HOTKEY
#define BUTTON_HOTKEY_CAPTION		L"단축키 변경"
#define BUTTON_HOTKEY_TOOLTIP		L"유틸리티 단축키 변경"

//ID_BUTTON_FILTER
#define BUTTON_FILTER_CAPTION		L"검색 필터 변경"
#define BUTTON_FILTER_TOOLTIP		L"검색할 창의 필터를 변경 (체크: 포함, 불확정 체크: 제외)"

//ID_BUTTON_CLIP
#define BUTTON_CLIP_CAPTION			L"커서 가두기"
#define BUTTON_CLIP_TOOLTIP			L"창의 영역 안으로 커서를 제한"

//ID_BUTTON_MODULE
#define BUTTON_MODULE_CAPTION		L"모듈 확인"
#define BUTTON_MODULE_TOOLTIP		L"프로세스에 로드된 모듈 목록 확인"

//ID_BUTTON_RUNTIME
#define BUTTON_RUNTIME_CAPTION		L"런타임 체크"
#define BUTTON_RUNTIME_TOOLTIP		L"프로세스 종료 시 시작 시간, 종료 시간, 가동 시간을 기록합니다"

//ID_BUTTON_STOP
#define BUTTON_STOP_CAPTION			L"창 일시 정지"
#define BUTTON_STOP_TOOLTIP			L"창의 활동을 일시 정지합니다"

//ID_BUTTON_RESUME
#define BUTTON_RESUME_CAPTION		L"창 활동 재개"
#define BUTTON_RESUME_TOOLTIP		L"창의 활동을 재개합니다"

//ID_LIST
#define LIST_TOOLTIP				L"프로세스 목록"

//Change
#define CHANGE_TEXT					L"변경"

//Notify
#define NOTIFY_HOTKEY				L"단축키 눌림"
#define NOTIFY_MOVE_ACTIVE			L"창 이동 후킹 활성화"
#define NOTIFY_MOVE_DEACTIVE		L"창 이동 후킹 비활성화"
#define NOTIFY_CLIP_ACTIVE			L"커서 가두기 활성화"
#define NOTIFY_CLIP_DEACTIVE		L"커서 가두기 비활성화"
#define NOTIFY_CLIP_FAILED			L"커서 가두기 실패"

//Menu
#define MENU_MOVE_TEXT				L"이동 활성화"
#define MENU_MOVE_TEXT_FORMAT		L"이동 활성화 (%ls)"
#define MENU_CLIP_TEXT				L"커서 가두기"
#define MENU_CLIP_TEXT_FORMAT		L"커서 가두기 (%ls)"
#define MENU_START_TEXT				L"시작 프로그램에 추가"
#define MENU_RUNTIME_TEXT			L"컨텍스트 메뉴에 런타임 체크 추가 (.exe)"
#define MENU_LOG_TEXT				L"로그"
#define MENU_CLOSE_TEXT				L"닫기"
#define MENU_DISCORD_TEXT           L"Discord 활동 설정..."
#define MENU_NOTIFICATION_RELAY_TEXT L"모바일 알림 중계"
#define MENU_NOTIFICATION_RELAY_SETTINGS_TEXT L"모바일 알림 중계 설정..."
#define MENU_NOTIFICATION_RELAY_ERROR_TEXT L"모바일 알림 중계를 시작할 수 없습니다."
#define MENU_NOTIFICATION_RELAY_SAVE_ERROR_TEXT L"모바일 알림 중계 설정을 저장할 수 없습니다."
#define MENU_COPY_PATH_TEXT         L"전체 경로 복사"
#define MENU_COPY_PATH_OPTION_TEXT  L"파일 탐색기에서 전체 경로 복사"
#define MENU_COPY_PATH_ERROR_TEXT   L"파일 탐색기 메뉴를 변경하지 못했습니다."

// Discord activity
#define DISCORD_TITLE               L"Discord 활동 설정"
#define DISCORD_ENABLED_TEXT        L"Discord 활동 상태 표시"
#define DISCORD_NAME_LABEL          L"표시 이름 (비우면 Discord 앱 이름 사용)"
#define DISCORD_DETAILS_LABEL       L"활동 내용 (UTF-8 최대 128바이트)"
#define DISCORD_SECONDS_LABEL       L"경과 시간(초, 5초마다 갱신, 비우면 자동)"
#define DISCORD_SECONDS_ERROR       L"0부터 315360000까지의 정수(초)를 입력하세요."
#define DISCORD_CONFIRM             L"확인"
#define DISCORD_CANCEL              L"취소"
#define DISCORD_ERROR_TITLE         L"Discord"
#define DISCORD_LENGTH_ERROR        L"각 항목은 UTF-8 기준 128바이트를 넘을 수 없습니다."
#define DISCORD_SAVE_ERROR          L"Discord 설정을 저장하지 못했습니다."
#define DISCORD_DEFAULT_DETAILS     L"창 관리 중"
#define DISCORD_STATE_LABEL         L"추가 상태 (선택)"
#define DISCORD_LARGE_LABEL         L"큰 이미지: 에셋 키 또는 URL"
#define DISCORD_SMALL_LABEL         L"작은 이미지: 에셋 키 또는 URL"
#define DISCORD_IMAGE_TEXT_LABEL    L"이미지 설명"
#define DISCORD_BUTTON1_LABEL       L"버튼 1: 이름 / URL"
#define DISCORD_BUTTON2_LABEL       L"버튼 2: 이름 / URL"
#define DISCORD_BUTTON_ERROR        L"각 버튼의 이름과 http:// 또는 https:// URL을 모두 입력하세요. 이름은 32자 이하여야 합니다."
#define DISCORD_FIELD_ERROR         L"입력한 내용이 허용된 길이를 넘거나 올바르지 않습니다."
#define DISCORD_TYPE_LABEL          L"활동 종류"
#define DISCORD_TYPE_PLAYING        L"플레이 중"
#define DISCORD_TYPE_LISTENING      L"듣는 중"
#define DISCORD_TYPE_WATCHING       L"시청 중"
#define DISCORD_TYPE_COMPETING      L"경쟁 중"
#define DISCORD_PARTY_LABEL         L"파티 ID (선택)"
#define DISCORD_PARTY_SIZE_LABEL    L"파티 인원: 현재 / 최대 (모두 입력하거나 비움)"
#define DISCORD_PARTY_ERROR         L"파티 현재 인원(0~999999)과 최대 인원(1~999999)을 모두 입력하세요."

//Link
#define LINK_STYLE					L"https://learn.microsoft.com/ko-kr/windows/win32/winmsg/window-styles"
#define LINK_EXSTYLE				L"https://learn.microsoft.com/ko-kr/windows/win32/winmsg/extended-window-styles"

//Log
#define LOG_FORMAT_NORMAL			L"%ls: %ls"
#define LOG_FORMAT_EXTRA			L"%ls: %ls(%ls)"
#define LOG_FORMAT_FILTER			L"%ls"
#define LOG_FORMAT_NW				L"%ls: %ls(%d)"
#define LOG_FORMAT_OPACITY			L"%ls: %ls(%d%%)"
#define LOG_FORMAT_HOTKEY			L"%ls"

#define LOG_CHANGE_FILTER			L"검색 필터 변경"
#define LOG_CHANGE_HOTKEY			L"단축키 변경"
#define LOG_NO_OR_NR_WINDOW			L"창이 없거나 창이 응답 없음 상태"
#define LOG_NO_PROGRAM				L"프로그램 없음"
#define LOG_SET_PROP				L"창 설정 변경"
#define LOG_CHANGE_CAPTION			L"창 제목 변경"
#define LOG_SET_OPACITY				L"창 불투명도 변경"
#define LOG_CHANGE_SCREEN			L"창 모드 변경"
#define LOG_CHANGE_SCREEN_WINDOW	L"창 모드"
#define LOG_CHANGE_SCREEN_FULL		L"전체 화면"
#define LOG_GET_COMMAND				L"프로세스 명령줄 확인"
#define LOG_CHANGE_CAPTURE			L"창 캡쳐 상태 변경"
#define LOG_SE_FAILED				L"프로그램 실행 실패"
#define LOG_OPEN_DIRECTORY			L"디렉토리 열기"
#define LOG_STOP_SCREEN				L"창 일시 정지"
#define LOG_RESUME_SCREEN			L"창 활동 재개"

//Dialog
#define DLG_PROP_TITLE				L"속성"
#define DLG_PROP_LINK_STYLE			L"윈도우 스타일 설명 보기 (클릭)"
#define DLG_PROP_LINK_EXSTYLE		L"확장 윈도우 스타일 설명 보기 (클릭)"
#define DLG_PROP_ADD_FILTER			L"초기화"
#define DLG_PROP_CONFIRM			L"확인"
#define DLG_PROP_CANCEL				L"취소"
#define DLG_PROP_TIME				L"런타임: %d시간 %d분 %d초 %03d"
#define DLG_PROP_TIME_ACC_DENIED	L"런타임: 액세스가 거부되어 불러올 수 없습니다."
#define DLG_THREAD_TIME				L"프로세스가 이미 탐지 상태입니다."
#define DLG_THREAD_HOUR				"시간"
#define DLG_THREAD_MINUTE			"분"
#define DLG_THREAD_SECOND			"초"

//Virtual Key
#define VK_NONE						L"(없음)"
