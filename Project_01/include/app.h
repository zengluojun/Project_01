#ifndef APP_H
#define APP_H

#ifndef UNICODE
#define UNICODE
#endif

#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>

// 窗口类名
#define WINDOW_CLASS_NAME L"Project01Window"

// 托盘图标ID
#define TRAY_ICON_ID 1

// 配置文件路径
#define CONFIG_FILE L"config.ini"

// 控件ID
#define IDC_PROCESS_LIST 1001
#define IDC_REFRESH_BUTTON 1002
#define IDC_SAVE_BUTTON 1003
#define IDC_CHECK_ALL 1004
#define IDC_UNCHECK_ALL 1005
#define IDC_PROCESS_MANAGER_BUTTON 1006
#define IDC_SEARCH_BOX 1007
#define IDC_PROCESS_DISPLAY 1008
#define IDC_MAIN_REFRESH_BUTTON 1009
#define IDC_CONFIG_BUTTON 1010

// 最大进程名称长度
#define MAX_PROCESS_NAME 260

// 自定义消息
#define WM_TRAYICON (WM_USER + 1)

// 函数声明
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow);
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK ProcessManagerWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK ConfigWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
BOOL InitTrayIcon(HWND hwnd);
BOOL ShowTrayIcon(HWND hwnd, BOOL show);
void CleanupTrayIcon(HWND hwnd);
void CreateControls(HWND hwnd);
void CreateProcessManagerControls(HWND hwnd);
void RefreshProcessList(HWND hwnd);
void CheckAllItems(HWND hwnd, BOOL check);
void SaveConfig(HWND hwnd);
void LoadConfig(HWND hwnd);
void ShowProcessManagerWindow(HWND hwndParent);
void ShowConfigWindow(HWND hwndParent);
void FilterProcessList(HWND hwnd);
HFONT InitializeFont(HWND hwnd);
void LoadAndDisplayConfig(HWND hwnd);
BOOL StartConfigFileMonitor(HWND hwnd);
void StopConfigFileMonitor();
DWORD WINAPI ConfigFileMonitorThread(LPVOID lpParam);

#endif // APP_H