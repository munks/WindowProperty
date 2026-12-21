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
#define BUTTON_PROP_CAPTION			L"Properties"
#define BUTTON_PROP_TOOLTIP			L"Set Window Properties"

//ID_BUTTON_NAME
#define BUTTON_NAME_CAPTION			L"Change Name"
#define BUTTON_NAME_TOOLTIP			L"Change Window Name"

//ID_BUTTON_SCREEN
#define BUTTON_SCREEN_CAPTION		L"Full Screen"
#define BUTTON_SCREEN_TOOLTIP		L"Set Window To Full Screen"

//ID_BUTTON_CMD
#define BUTTON_CMD_CAPTION			L"Command Line"
#define BUTTON_CMD_TOOLTIP			L"Get Process Command Line (dllinjector Needed)"

//ID_BUTtON_OPACITY
#define BUTTON_OPACITY_CAPTION		L"Set Opacity"
#define BUTTON_OPACITY_TOOLTIP		L"Set Window's Opacity"

//ID_BUTTON_MOVE
#define BUTTON_MOVE_CAPTION			L"Move Active"
#define BUTTON_MOVE_TOOLTIP			L"Window Move Hook Active"

//ID_BUTTON_OPEN
#define BUTTON_OPEN_CAPTION			L"Open Folder"
#define BUTTON_OPEN_TOOLTIP			L"Open Execute File Directory"

//ID_BUTTON_CAPTURE
#define BUTTON_CAPTURE_CAPTION		L"Include Capture"
#define BUTTON_CAPTURE_CAPTION_2	L"Exclude Capture"
#define BUTTON_CAPTURE_TOOLTIP		L"Include/Exclude Window From Capture Screen (dllinjector Needed)"

//ID_BUTTON_HOTKEY
#define BUTTON_HOTKEY_CAPTION		L"Change Hotkey"
#define BUTTON_HOTKEY_TOOLTIP		L"Change Utilities Hotkey"

//ID_BUTTON_FILTER
#define BUTTON_FILTER_CAPTION		L"Change Filter"
#define BUTTON_FILTER_TOOLTIP		L"Search Filter Change (Checked: Include, Indeterminate: Exclude)"

//ID_BUTTON_CLIP
#define BUTTON_CLIP_CAPTION			L"Clip Cursor"
#define BUTTON_CLIP_TOOLTIP			L"Restrict Cursor To Window Rectangle"

//ID_BUTTON_MODULE
#define BUTTON_MODULE_CAPTION		L"Module Check"
#define BUTTON_MODULE_TOOLTIP		L"Check Loaded Module List On Process"

//ID_BUTTON_RUNTIME
#define BUTTON_RUNTIME_CAPTION		L"Check Runtime"
#define BUTTON_RUNTIME_TOOLTIP		L"When Process Terminated, Record Start Time, End Time, Runtime"

//ID_BUTTON_STOP
#define BUTTON_STOP_CAPTION			L"Pause Window"
#define BUTTON_STOP_TOOLTIP			L"Pause Window Activity"

//ID_BUTTON_RESUME
#define BUTTON_RESUME_CAPTION		L"Resume Window"
#define BUTTON_RESUME_TOOLTIP		L"Resume Window Activity"

//ID_LIST
#define LIST_TOOLTIP				L"List Of Processes"

//Change
#define CHANGE_TEXT					L"Change"

//Notify
#define NOTIFY_HOTKEY				L"Hotkey Pressed"
#define NOTIFY_MOVE_ACTIVE			L"Window Move Active"
#define NOTIFY_MOVE_DEACTIVE		L"Window Move Deactive"
#define NOTIFY_CLIP_ACTIVE			L"Clip Cursor Active"
#define NOTIFY_CLIP_DEACTIVE		L"Clip Cursor Deactive"
#define NOTIFY_CLIP_FAILED			L"Clip Cursor Failed"

//Menu
#define MENU_MOVE_TEXT				L"Move Active"
#define MENU_MOVE_TEXT_FORMAT		L"Move Active (%ls)"
#define MENU_CLIP_TEXT				L"Clip Cursor"
#define MENU_CLIP_TEXT_FORMAT		L"Clip Cursor (%ls)"
#define MENU_START_TEXT				L"Add Startup"
#define MENU_RUNTIME_TEXT			L"Add Check Runtime On Context Menu (.exe)"
#define MENU_LOG_TEXT				L"Log"
#define MENU_CLOSE_TEXT				L"Close"
#define MENU_DISCORD_TEXT           L"Discord activity settings..."
#define MENU_NOTIFICATION_RELAY_TEXT L"Mobile notification relay"
#define MENU_NOTIFICATION_RELAY_SETTINGS_TEXT L"Mobile relay settings..."
#define MENU_NOTIFICATION_RELAY_ERROR_TEXT L"Could not start the mobile notification relay."
#define MENU_NOTIFICATION_RELAY_SAVE_ERROR_TEXT L"Could not save the mobile relay setting."
#define MENU_COPY_PATH_TEXT         L"Copy full path"
#define MENU_COPY_PATH_OPTION_TEXT  L"Copy full path in File Explorer"
#define MENU_COPY_PATH_ERROR_TEXT   L"Could not update the File Explorer menu."

// Discord activity
#define DISCORD_TITLE               L"Discord activity settings"
#define DISCORD_ENABLED_TEXT        L"Show Discord activity"
#define DISCORD_NAME_LABEL          L"Display name (blank uses Discord app name)"
#define DISCORD_DETAILS_LABEL       L"Activity details (up to 128 UTF-8 bytes)"
#define DISCORD_SECONDS_LABEL       L"Elapsed seconds (refreshes every 5s; blank: auto)"
#define DISCORD_SECONDS_ERROR       L"Enter a whole number from 0 to 315360000 seconds."
#define DISCORD_CONFIRM             L"OK"
#define DISCORD_CANCEL              L"Cancel"
#define DISCORD_ERROR_TITLE         L"Discord"
#define DISCORD_LENGTH_ERROR        L"Each field must be at most 128 UTF-8 bytes."
#define DISCORD_SAVE_ERROR          L"Could not save Discord settings."
#define DISCORD_DEFAULT_DETAILS     L"Managing windows"
#define DISCORD_STATE_LABEL         L"Additional state (optional)"
#define DISCORD_LARGE_LABEL         L"Large image: asset key or URL"
#define DISCORD_SMALL_LABEL         L"Small image: asset key or URL"
#define DISCORD_IMAGE_TEXT_LABEL    L"Image hover text"
#define DISCORD_BUTTON1_LABEL       L"Button 1: label / URL"
#define DISCORD_BUTTON2_LABEL       L"Button 2: label / URL"
#define DISCORD_BUTTON_ERROR        L"Each button needs both a label and an http:// or https:// URL. Labels must be at most 32 characters."
#define DISCORD_FIELD_ERROR         L"One or more fields exceed the allowed length or contain invalid text."
#define DISCORD_TYPE_LABEL          L"Activity type"
#define DISCORD_TYPE_PLAYING        L"Playing"
#define DISCORD_TYPE_LISTENING      L"Listening"
#define DISCORD_TYPE_WATCHING       L"Watching"
#define DISCORD_TYPE_COMPETING      L"Competing"
#define DISCORD_PARTY_LABEL         L"Party ID (optional)"
#define DISCORD_PARTY_SIZE_LABEL    L"Party size: current / maximum (both optional)"
#define DISCORD_PARTY_ERROR         L"Enter both party sizes: 0 to 999999 current and 1 to 999999 maximum."

//Link
#define LINK_STYLE					L"https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles"
#define LINK_EXSTYLE				L"https://learn.microsoft.com/en-us/windows/win32/winmsg/extended-window-styles"

//Log
#define LOG_FORMAT_NORMAL			L"%ls: %ls"
#define LOG_FORMAT_EXTRA			L"%ls: %ls(%ls)"
#define LOG_FORMAT_FILTER			L"%ls"
#define LOG_FORMAT_NW				L"%ls: %ls(%d)"
#define LOG_FORMAT_OPACITY			L"%ls: %ls(%d%%)"
#define LOG_FORMAT_HOTKEY			L"%ls"

#define LOG_CHANGE_FILTER			L"Search Filter Change"
#define LOG_CHANGE_HOTKEY			L"Hotkey Change"
#define LOG_NO_OR_NR_WINDOW			L"No Window Or Not Responding"
#define LOG_NO_PROGRAM				L"No Program"
#define LOG_SET_PROP				L"Window Prop Change"
#define LOG_CHANGE_CAPTION			L"Window Caption Change"
#define LOG_SET_OPACITY				L"Window Opacity Change"
#define LOG_CHANGE_SCREEN			L"Window Mode Change"
#define LOG_CHANGE_SCREEN_WINDOW	L"Windowed"
#define LOG_CHANGE_SCREEN_FULL		L"Full Screen"
#define LOG_GET_COMMAND				L"Process Command Line Check"
#define LOG_CHANGE_CAPTURE			L"Window Capture State Change"
#define LOG_SE_FAILED				L"Program Run Failed"
#define LOG_OPEN_DIRECTORY			L"Open Directory"
#define LOG_STOP_SCREEN				L"Window Activity Pause"
#define LOG_RESUME_SCREEN			L"Window Activity Resume"

//Dialog
#define DLG_PROP_TITLE				L"Properties"
#define DLG_PROP_LINK_STYLE			L"See Window Style Description (Click)"
#define DLG_PROP_LINK_EXSTYLE		L"See Extended Window Style Description (Click)"
#define DLG_PROP_ADD_FILTER			L"Reset"
#define DLG_PROP_CONFIRM			L"Confirm"
#define DLG_PROP_CANCEL				L"Cancel"
#define DLG_PROP_TIME				L"Runtime: %dh %dm %ds %03d"
#define DLG_PROP_TIME_ACC_DENIED	L"Runtime: Unable to load because access denied."
#define DLG_THREAD_TIME				L"The process is already in detection state."
#define DLG_THREAD_HOUR				"h"
#define DLG_THREAD_MINUTE			"m"
#define DLG_THREAD_SECOND			"s"

//Virtual Key
#define VK_NONE						L"(None)"
