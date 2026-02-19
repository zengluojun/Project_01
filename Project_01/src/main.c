#include "../include/app.h"
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <tchar.h>
#include <tlhelp32.h>
#include <psapi.h>

// 全局变量
NOTIFYICONDATA nid = {0};
HINSTANCE hInst = NULL;
HWND hProcessList = NULL;
HWND hProcessManagerWindow = NULL;
HWND hSearchBox = NULL;
HWND hProcessDisplay = NULL;
HWND hConfigWindow = NULL;
HFONT hFont = NULL;

// 配置文件监控相关变量
HANDLE hMonitorThread = NULL;
HANDLE hMonitorEvent = NULL;
BOOL bMonitoring = FALSE;

// 主窗口过程函数
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_CREATE:
        // 初始化字体
        hFont = InitializeFont(hwnd);

        // 创建控件
        CreateControls(hwnd);

        // 加载并显示配置
        LoadAndDisplayConfig(hwnd);

        // 初始化托盘图标
        if (!InitTrayIcon(hwnd))
        {
            MessageBox(hwnd, L"Failed to initialize tray icon", L"Error", MB_OK | MB_ICONERROR);
            PostQuitMessage(1);
        }
        break;

    case WM_DESTROY:
        // 清理字体
        if (hFont != NULL)
        {
            DeleteObject(hFont);
            hFont = NULL;
        }

        // 清理托盘图标
        CleanupTrayIcon(hwnd);
        PostQuitMessage(0);
        break;

    case WM_TRAYICON:
        // 处理托盘图标消息
        if (lParam == WM_LBUTTONDBLCLK)
        {
            // 双击托盘图标显示/隐藏主窗口
            if (IsWindowVisible(hwnd))
            {
                ShowWindow(hwnd, SW_HIDE);
            }
            else
            {
                ShowWindow(hwnd, SW_SHOW);
                SetForegroundWindow(hwnd);
            }
        }
        else if (lParam == WM_RBUTTONDOWN)
        {
            // 右键点击托盘图标显示上下文菜单
            POINT pt;
            GetCursorPos(&pt);

            HMENU hMenu = CreatePopupMenu();
            AppendMenu(hMenu, MF_STRING, 1, L"显示");
            AppendMenu(hMenu, MF_STRING, 2, L"隐藏");
            AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
            AppendMenu(hMenu, MF_STRING, 3, L"退出");

            SetForegroundWindow(hwnd);
            TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
            DestroyMenu(hMenu);
        }
        break;

    case WM_COMMAND:
        // 处理菜单命令和控件通知
        switch (LOWORD(wParam))
        {
        case 1: // 显示
            ShowWindow(hwnd, SW_SHOW);
            SetForegroundWindow(hwnd);
            break;
        case 2: // 隐藏
            ShowWindow(hwnd, SW_HIDE);
            break;
        case 3: // 退出
            DestroyWindow(hwnd);
            break;
        case IDC_PROCESS_MANAGER_BUTTON: // 进程管理器按钮
            ShowProcessManagerWindow(hwnd);
            break;
        case IDC_MAIN_REFRESH_BUTTON: // 主窗口刷新按钮
            LoadAndDisplayConfig(hwnd);
            break;
        case IDC_CONFIG_BUTTON: // 配置按钮
            ShowConfigWindow(hwnd);
            break;
        }
        break;

    case WM_SIZE:
        // 最小化窗口时隐藏到托盘
        if (wParam == SIZE_MINIMIZED)
        {
            ShowWindow(hwnd, SW_HIDE);
        }
        break;

    case WM_KEYDOWN:
        // 处理F5键刷新
        if (wParam == VK_F5)
        {
            LoadAndDisplayConfig(hwnd);
            // 如果进程管理器窗口存在，也刷新它
            if (hProcessManagerWindow != NULL && IsWindow(hProcessManagerWindow))
            {
                RefreshProcessList(hProcessManagerWindow);
                FilterProcessList(hProcessManagerWindow);
            }
            return 0;
        }
        break;

    default:
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
    return 0;
}

// 初始化托盘图标
BOOL InitTrayIcon(HWND hwnd)
{
    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = hwnd;
    nid.uID = TRAY_ICON_ID;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;

    // 加载应用程序图标
    nid.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    if (nid.hIcon == NULL)
    {
        return FALSE;
    }

    // 设置工具提示
    wcscpy_s(nid.szTip, ARRAYSIZE(nid.szTip), L"Project_01");

    // 添加托盘图标
    if (!Shell_NotifyIcon(NIM_ADD, &nid))
    {
        return FALSE;
    }

    return TRUE;
}

// 显示或隐藏托盘图标
BOOL ShowTrayIcon(HWND hwnd, BOOL show)
{
    if (show)
    {
        return Shell_NotifyIcon(NIM_ADD, &nid);
    }
    else
    {
        return Shell_NotifyIcon(NIM_DELETE, &nid);
    }
}

// 清理托盘图标
void CleanupTrayIcon(HWND hwnd)
{
    Shell_NotifyIcon(NIM_DELETE, &nid);
}

// WinMain入口函数
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    hInst = hInstance;

    // 注册窗口类
    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = WINDOW_CLASS_NAME;

    if (!RegisterClassEx(&wc))
    {
        MessageBox(NULL, L"Window Registration Failed!", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    // 创建主窗口
    HWND hwnd = CreateWindowEx(
        0,
        WINDOW_CLASS_NAME,
        L"Project_01",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        800, 600,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (hwnd == NULL)
    {
        MessageBox(NULL, L"Window Creation Failed!", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    // 显示和更新窗口
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // 消息循环
    MSG msg = {0};
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}

// 创建控件
void CreateControls(HWND hwnd)
{
    // 创建进程显示标签
    hProcessDisplay = CreateWindowEx(
        0,
        L"STATIC",
        L"",
        WS_CHILD | WS_VISIBLE | SS_CENTER | SS_CENTERIMAGE,
        0, 0, 800, 100,
        hwnd,
        (HMENU)IDC_PROCESS_DISPLAY,
        hInst,
        NULL
    );

    // 设置字体
    if (hFont != NULL)
    {
        SendMessage(hProcessDisplay, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    // 计算按钮位置，使其居中显示
    int buttonWidth = 120;
    int buttonHeight = 40;
    int buttonSpacing = 20;
    int totalWidth = buttonWidth * 3 + buttonSpacing * 2;
    int startX = (800 - totalWidth) / 2;

    // 创建进程管理器按钮
    HWND hButton = CreateWindowEx(
        0,
        L"BUTTON",
        L"进程管理器",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        startX, 110, buttonWidth, buttonHeight,
        hwnd,
        (HMENU)IDC_PROCESS_MANAGER_BUTTON,
        hInst,
        NULL
    );

    // 设置字体
    if (hFont != NULL)
    {
        SendMessage(hButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    // 创建刷新按钮
    HWND hRefreshButton = CreateWindowEx(
        0,
        L"BUTTON",
        L"刷新",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        startX + buttonWidth + buttonSpacing, 110, buttonWidth, buttonHeight,
        hwnd,
        (HMENU)IDC_MAIN_REFRESH_BUTTON,
        hInst,
        NULL
    );

    // 设置字体
    if (hFont != NULL)
    {
        SendMessage(hRefreshButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    // 创建配置按钮
    HWND hConfigButton = CreateWindowEx(
        0,
        L"BUTTON",
        L"配置",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        startX + (buttonWidth + buttonSpacing) * 2, 110, buttonWidth, buttonHeight,
        hwnd,
        (HMENU)IDC_CONFIG_BUTTON,
        hInst,
        NULL
    );

    // 设置字体
    if (hFont != NULL)
    {
        SendMessage(hConfigButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    }
}

// 刷新进程列表
void RefreshProcessList(HWND hwnd)
{
    // 清空列表框
    SendMessage(hProcessList, LB_RESETCONTENT, 0, 0);

    // 创建进程快照
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE)
    {
        MessageBox(hwnd, L"无法创建进程快照", L"错误", MB_OK | MB_ICONERROR);
        return;
    }

    // 遍历进程
    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);

    if (Process32First(hSnapshot, &pe32))
    {
        do
        {
            // 添加进程名称到列表框
            SendMessage(hProcessList, LB_ADDSTRING, 0, (LPARAM)pe32.szExeFile);
        } while (Process32Next(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
}

// 全选或取消全选
void CheckAllItems(HWND hwnd, BOOL check)
{
    int count = SendMessage(hProcessList, LB_GETCOUNT, 0, 0);
    for (int i = 0; i < count; i++)
    {
        if (check)
        {
            SendMessage(hProcessList, LB_SETSEL, TRUE, i);
        }
        else
        {
            SendMessage(hProcessList, LB_SETSEL, FALSE, i);
        }
    }
}

// 保存配置
void SaveConfig(HWND hwnd)
{
    HANDLE hFile = CreateFile(
        CONFIG_FILE,
        GENERIC_WRITE,
        0,
        NULL,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE)
    {
        MessageBox(hwnd, L"无法创建配置文件", L"错误", MB_OK | MB_ICONERROR);
        return;
    }

    // 获取选中的进程
    int count = SendMessage(hProcessList, LB_GETCOUNT, 0, 0);
    for (int i = 0; i < count; i++)
    {
        if (SendMessage(hProcessList, LB_GETSEL, i, 0) > 0)
        {
            WCHAR processName[MAX_PROCESS_NAME];
            SendMessage(hProcessList, LB_GETTEXT, i, (LPARAM)processName);

            // 写入配置文件
            DWORD bytesWritten;
            WriteFile(hFile, processName, (wcslen(processName) + 1) * sizeof(WCHAR), &bytesWritten, NULL);
        }
    }

    CloseHandle(hFile);
}

// 加载配置
void LoadConfig(HWND hwnd)
{
    // 先刷新进程列表
    RefreshProcessList(hwnd);

    HANDLE hFile = CreateFile(
        CONFIG_FILE,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE)
    {
        // 配置文件不存在，不执行任何操作
        return;
    }

    // 读取配置文件
    LARGE_INTEGER fileSize;
    GetFileSizeEx(hFile, &fileSize);

    if (fileSize.QuadPart == 0)
    {
        CloseHandle(hFile);
        return;
    }

    WCHAR* buffer = (WCHAR*)malloc((size_t)fileSize.QuadPart + sizeof(WCHAR));
    if (buffer == NULL)
    {
        CloseHandle(hFile);
        return;
    }

    DWORD bytesRead;
    ReadFile(hFile, buffer, (DWORD)fileSize.QuadPart, &bytesRead, NULL);
    CloseHandle(hFile);

    buffer[bytesRead / sizeof(WCHAR)] = 0;

    // 解析配置文件
    WCHAR* p = buffer;
    while (*p != L'\0')
    {
        // 在列表框中查找并选中进程
        int index = SendMessage(hProcessList, LB_FINDSTRINGEXACT, -1, (LPARAM)p);
        if (index != LB_ERR)
        {
            SendMessage(hProcessList, LB_SETSEL, TRUE, index);
        }

        // 移动到下一个字符串
        p += wcslen(p) + 1;
    }

    free(buffer);
}

// 初始化字体
HFONT InitializeFont(HWND hwnd)
{
    // 尝试加载 Maple Mono NF CN 字体
    HFONT hFont = CreateFont(
        20,                        // 字体高度
        0,                         // 字体宽度
        0,                         // 字体倾斜角度
        0,                         // 字体方向
        FW_NORMAL,                 // 字体粗细
        FALSE,                     // 斜体
        FALSE,                     // 下划线
        FALSE,                     // 删除线
        DEFAULT_CHARSET,           // 字符集
        OUT_DEFAULT_PRECIS,        // 输出精度
        CLIP_DEFAULT_PRECIS,       // 裁剪精度
        CLEARTYPE_QUALITY,         // 输出质量
        DEFAULT_PITCH | FF_DONTCARE, // 字体间距和族
        L"Maple Mono NF CN"        // 字体名称
    );

    // 如果加载失败，使用黑体
    if (hFont == NULL)
    {
        hFont = CreateFont(
            20,                        // 字体高度
            0,                         // 字体宽度
            0,                         // 字体倾斜角度
            0,                         // 字体方向
            FW_NORMAL,                 // 字体粗细
            FALSE,                     // 斜体
            FALSE,                     // 下划线
            FALSE,                     // 删除线
            DEFAULT_CHARSET,           // 字符集
            OUT_DEFAULT_PRECIS,        // 输出精度
            CLIP_DEFAULT_PRECIS,       // 裁剪精度
            CLEARTYPE_QUALITY,         // 输出质量
            DEFAULT_PITCH | FF_DONTCARE, // 字体间距和族
            L"黑体"                    // 字体名称
        );
    }

    return hFont;
}

// 进程管理器窗口过程函数
LRESULT CALLBACK ProcessManagerWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_CREATE:
        // 创建进程管理器窗口的控件
        CreateProcessManagerControls(hwnd);
        // 加载配置并选中已有进程
        LoadConfig(hwnd);
        break;

    case WM_COMMAND:
        // 处理菜单命令和控件通知
        switch (LOWORD(wParam))
        {
        case IDC_REFRESH_BUTTON: // 刷新按钮
            RefreshProcessList(hwnd);
            // 刷新后重新应用搜索过滤
            FilterProcessList(hwnd);
            break;
        case IDC_SAVE_BUTTON: // 保存按钮
            SaveConfig(hwnd);

            // 更新主窗口显示
            HWND hParent = GetParent(hwnd);
            if (hParent != NULL)
            {
                LoadAndDisplayConfig(hParent);
            }

            // 显示保存成功提示
            MessageBox(hwnd, L"配置已保存", L"提示", MB_OK | MB_ICONINFORMATION);

            // 关闭进程选择窗口
            PostMessage(hwnd, WM_CLOSE, 0, 0);
            break;
        case IDC_CHECK_ALL: // 全选
            CheckAllItems(hwnd, TRUE);
            break;
        case IDC_UNCHECK_ALL: // 取消全选
            CheckAllItems(hwnd, FALSE);
            break;
        case IDC_SEARCH_BOX: // 搜索框
            if (HIWORD(wParam) == EN_CHANGE)
            {
                // 搜索框内容改变时，实时过滤进程列表
                FilterProcessList(hwnd);
            }
            break;
        }
        break;

    case WM_CLOSE:
        // 关闭窗口并将焦点设置回父窗口
        HWND hParent = GetParent(hwnd);
        if (hParent != NULL)
        {
            SetForegroundWindow(hParent);
            SetFocus(hParent);
        }
        ShowWindow(hwnd, SW_HIDE);
        return 0;

    case WM_DESTROY:
        // 清理字体
        if (hFont != NULL)
        {
            // 注意：不删除字体，因为主窗口还在使用
        }
        break;

    default:
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
    return 0;
}

// 创建进程管理器窗口的控件
void CreateProcessManagerControls(HWND hwnd)
{
    // 创建搜索框
    hSearchBox = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        10, 10, 860, 25,
        hwnd,
        (HMENU)IDC_SEARCH_BOX,
        hInst,
        NULL
    );

    // 设置字体
    if (hFont != NULL)
    {
        SendMessage(hSearchBox, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    // 创建进程列表框
    hProcessList = CreateWindowEx(
        0,
        L"LISTBOX",
        L"",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_MULTIPLESEL | WS_HSCROLL,
        10, 45, 860, 560,
        hwnd,
        (HMENU)IDC_PROCESS_LIST,
        hInst,
        NULL
    );

    // 设置字体
    if (hFont != NULL)
    {
        SendMessage(hProcessList, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    // 创建刷新按钮
    HWND hRefreshButton = CreateWindowEx(
        0,
        L"BUTTON",
        L"刷新进程",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        10, 620, 100, 30,
        hwnd,
        (HMENU)IDC_REFRESH_BUTTON,
        hInst,
        NULL
    );

    // 设置字体
    if (hFont != NULL)
    {
        SendMessage(hRefreshButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    // 创建保存按钮
    HWND hSaveButton = CreateWindowEx(
        0,
        L"BUTTON",
        L"保存配置",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        120, 620, 100, 30,
        hwnd,
        (HMENU)IDC_SAVE_BUTTON,
        hInst,
        NULL
    );

    // 设置字体
    if (hFont != NULL)
    {
        SendMessage(hSaveButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    // 创建全选按钮
    HWND hCheckAllButton = CreateWindowEx(
        0,
        L"BUTTON",
        L"全选",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        230, 620, 100, 30,
        hwnd,
        (HMENU)IDC_CHECK_ALL,
        hInst,
        NULL
    );

    // 设置字体
    if (hFont != NULL)
    {
        SendMessage(hCheckAllButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    // 创建取消全选按钮
    HWND hUncheckAllButton = CreateWindowEx(
        0,
        L"BUTTON",
        L"取消全选",
        WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
        340, 620, 100, 30,
        hwnd,
        (HMENU)IDC_UNCHECK_ALL,
        hInst,
        NULL
    );

    // 设置字体
    if (hFont != NULL)
    {
        SendMessage(hUncheckAllButton, WM_SETFONT, (WPARAM)hFont, TRUE);
    }

    // 加载配置文件
    LoadConfig(hwnd);
}

// 显示进程管理器窗口
void ShowProcessManagerWindow(HWND hwndParent)
{
    // 如果窗口已存在，显示它并重新加载配置
    if (hProcessManagerWindow != NULL && IsWindow(hProcessManagerWindow))
    {
        ShowWindow(hProcessManagerWindow, SW_SHOW);
        SetForegroundWindow(hProcessManagerWindow);
        // 重新加载配置并选中已有进程
        LoadConfig(hProcessManagerWindow);
        return;
    }

    // 注册进程管理器窗口类
    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = ProcessManagerWindowProc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"ProcessManagerWindow";

    static BOOL classRegistered = FALSE;
    if (!classRegistered)
    {
        if (!RegisterClassEx(&wc))
        {
            MessageBox(hwndParent, L"无法注册进程管理器窗口类", L"错误", MB_OK | MB_ICONERROR);
            return;
        }
        classRegistered = TRUE;
    }

    // 创建进程管理器窗口
    hProcessManagerWindow = CreateWindowEx(
        0,
        L"ProcessManagerWindow",
        L"进程管理器",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        900, 700,
        hwndParent,
        NULL,
        hInst,
        NULL
    );

    if (hProcessManagerWindow == NULL)
    {
        MessageBox(hwndParent, L"无法创建进程管理器窗口", L"错误", MB_OK | MB_ICONERROR);
        return;
    }

    // 显示窗口
    ShowWindow(hProcessManagerWindow, SW_SHOW);
    UpdateWindow(hProcessManagerWindow);
}

// 过滤进程列表
void FilterProcessList(HWND hwnd)
{
    // 保存当前选中的进程名称
    int count = SendMessage(hProcessList, LB_GETCOUNT, 0, 0);
    WCHAR** selectedProcesses = NULL;
    int selectedCount = 0;

    if (count > 0)
    {
        selectedProcesses = (WCHAR**)malloc(count * sizeof(WCHAR*));
        if (selectedProcesses != NULL)
        {
            for (int i = 0; i < count; i++)
            {
                if (SendMessage(hProcessList, LB_GETSEL, i, 0))
                {
                    WCHAR* processName = (WCHAR*)malloc(MAX_PROCESS_NAME * sizeof(WCHAR));
                    if (processName != NULL)
                    {
                        SendMessage(hProcessList, LB_GETTEXT, i, (LPARAM)processName);
                        selectedProcesses[selectedCount++] = processName;
                    }
                }
            }
        }
    }

    // 获取搜索框中的文本
    WCHAR searchText[MAX_PROCESS_NAME];
    GetWindowText(hSearchBox, searchText, MAX_PROCESS_NAME);

    // 清空列表框
    SendMessage(hProcessList, LB_RESETCONTENT, 0, 0);

    // 创建进程快照
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE)
    {
        // 释放内存
        if (selectedProcesses != NULL)
        {
            for (int i = 0; i < selectedCount; i++)
            {
                free(selectedProcesses[i]);
            }
            free(selectedProcesses);
        }
        return;
    }

    // 遍历进程
    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);

    if (Process32First(hSnapshot, &pe32))
    {
        do
        {
            // 复制进程名称
            WCHAR processName[MAX_PROCESS_NAME];
            wcscpy_s(processName, MAX_PROCESS_NAME, pe32.szExeFile);

            // 移除进程后缀
            WCHAR* dot = wcsrchr(processName, L'.');
            if (dot != NULL)
            {
                *dot = L'\0';
            }

            // 检查进程名称（不含后缀）是否包含搜索文本
            if (wcslen(searchText) == 0 || wcsstr(processName, searchText) != NULL)
            {
                // 添加进程名称到列表框
                SendMessage(hProcessList, LB_ADDSTRING, 0, (LPARAM)pe32.szExeFile);
            }
        } while (Process32Next(hSnapshot, &pe32));
    }

    CloseHandle(hSnapshot);
}

// 加载并显示配置
void LoadAndDisplayConfig(HWND hwnd)
{
    HANDLE hFile = CreateFile(
        CONFIG_FILE,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE)
    {
        // 配置文件不存在，显示提示信息
        SetWindowText(hProcessDisplay, L"请添加进程");
        return;
    }

    // 读取配置文件
    LARGE_INTEGER fileSize;
    GetFileSizeEx(hFile, &fileSize);

    if (fileSize.QuadPart == 0)
    {
        CloseHandle(hFile);
        SetWindowText(hProcessDisplay, L"请添加进程");
        return;
    }

    WCHAR* buffer = (WCHAR*)malloc((size_t)fileSize.QuadPart + sizeof(WCHAR));
    if (buffer == NULL)
    {
        CloseHandle(hFile);
        SetWindowText(hProcessDisplay, L"请添加进程");
        return;
    }

    DWORD bytesRead;
    ReadFile(hFile, buffer, (DWORD)fileSize.QuadPart, &bytesRead, NULL);
    CloseHandle(hFile);

    buffer[bytesRead / sizeof(WCHAR)] = L' ';

    // 解析配置文件，构建显示字符串
    WCHAR displayText[MAX_PROCESS_NAME * 10] = L"";
    WCHAR* p = buffer;
    int count = 0;

    while (*p != L' ' && count < 10)
    {
        // 添加进程名称到显示字符串
        if (count > 0)
        {
            wcscat_s(displayText, MAX_PROCESS_NAME * 10, L" ");
        }
        wcscat_s(displayText, MAX_PROCESS_NAME * 10, p);

        // 移动到下一个字符串
        p += wcslen(p) + 1;
        count++;
    }

    if (count > 0)
    {
        SetWindowText(hProcessDisplay, displayText);
    }
    else
    {
        SetWindowText(hProcessDisplay, L"请添加进程");
    }

    free(buffer);
}

// 启动配置文件监控
BOOL StartConfigFileMonitor(HWND hwnd)
{
    if (bMonitoring)
    {
        return TRUE; // 已经在监控中
    }

    // 创建事件对象用于通知线程退出
    hMonitorEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (hMonitorEvent == NULL)
    {
        return FALSE;
    }

    // 创建监控线程
    hMonitorThread = CreateThread(
        NULL,
        0,
        ConfigFileMonitorThread,
        hwnd,
        0,
        NULL
    );

    if (hMonitorThread == NULL)
    {
        CloseHandle(hMonitorEvent);
        hMonitorEvent = NULL;
        return FALSE;
    }

    bMonitoring = TRUE;
    return TRUE;
}

// 停止配置文件监控
void StopConfigFileMonitor()
{
    if (!bMonitoring)
    {
        return;
    }

    // 设置事件通知线程退出
    if (hMonitorEvent != NULL)
    {
        SetEvent(hMonitorEvent);
    }

    // 等待线程结束
    if (hMonitorThread != NULL)
    {
        WaitForSingleObject(hMonitorThread, 5000);
        CloseHandle(hMonitorThread);
        hMonitorThread = NULL;
    }

    // 关闭事件对象
    if (hMonitorEvent != NULL)
    {
        CloseHandle(hMonitorEvent);
        hMonitorEvent = NULL;
    }

    bMonitoring = FALSE;
}

// 配置文件监控线程
DWORD WINAPI ConfigFileMonitorThread(LPVOID lpParam)
{
    HWND hwnd = (HWND)lpParam;
    WCHAR configPath[MAX_PATH];

    // 获取当前工作目录
    GetCurrentDirectory(MAX_PATH, configPath);
    wcscat_s(configPath, MAX_PATH, L"\\");
    wcscat_s(configPath, MAX_PATH, CONFIG_FILE);

    // 打开目录句柄
    HANDLE hDir = CreateFile(
        L".",
        FILE_LIST_DIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED,
        NULL
    );

    if (hDir == INVALID_HANDLE_VALUE)
    {
        return 1;
    }

    BYTE buffer[1024];
    DWORD bytesReturned;
    OVERLAPPED overlapped = {0};
    overlapped.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

    HANDLE hEvents[2];
    hEvents[0] = hMonitorEvent;
    hEvents[1] = overlapped.hEvent;

    while (TRUE)
    {
        // 开始异步读取目录变化
        BOOL result = ReadDirectoryChangesW(
            hDir,
            buffer,
            sizeof(buffer),
            FALSE,
            FILE_NOTIFY_CHANGE_LAST_WRITE | FILE_NOTIFY_CHANGE_FILE_NAME,
            &bytesReturned,
            &overlapped,
            NULL
        );

        if (!result)
        {
            break;
        }

        // 等待事件
        DWORD waitResult = WaitForMultipleObjects(2, hEvents, FALSE, INFINITE);

        if (waitResult == WAIT_OBJECT_0)
        {
            // 退出事件被触发
            break;
        }
        else if (waitResult == WAIT_OBJECT_0 + 1)
        {
            // 目录变化事件被触发
            DWORD bytesTransferred;
            if (GetOverlappedResult(hDir, &overlapped, &bytesTransferred, FALSE))
            {
                FILE_NOTIFY_INFORMATION* pNotify = (FILE_NOTIFY_INFORMATION*)buffer;

                while (TRUE)
                {
                    // 检查是否是配置文件变化
                    if (pNotify->FileNameLength > 0)
                    {
                        WCHAR fileName[MAX_PATH];
                        wcsncpy_s(fileName, MAX_PATH, pNotify->FileName, pNotify->FileNameLength / sizeof(WCHAR));
                        fileName[pNotify->FileNameLength / sizeof(WCHAR)] = L' ';

                        if (_wcsicmp(fileName, CONFIG_FILE) == 0)
                        {
                            // 配置文件发生变化，通知主窗口更新显示
                            PostMessage(hwnd, WM_COMMAND, IDC_PROCESS_DISPLAY, 0);
                            // 如果进程管理器窗口存在，也通知它更新
                            if (hProcessManagerWindow != NULL && IsWindow(hProcessManagerWindow))
                            {
                                PostMessage(hProcessManagerWindow, WM_COMMAND, IDC_REFRESH_BUTTON, 0);
                            }
                            break;
                        }
                    }

                    // 移动到下一个通知
                    if (pNotify->NextEntryOffset == 0)
                    {
                        break;
                    }
                    pNotify = (FILE_NOTIFY_INFORMATION*)((BYTE*)pNotify + pNotify->NextEntryOffset);
                }
            }
        }

        ResetEvent(overlapped.hEvent);
    }

    CloseHandle(overlapped.hEvent);
    CloseHandle(hDir);
    return 0;
}

// 配置窗口过程函数
LRESULT CALLBACK ConfigWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_CREATE:
        // 初始化字体
        if (hFont == NULL)
        {
            hFont = InitializeFont(hwnd);
        }
        break;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDCANCEL:
            DestroyWindow(hwnd);
            break;
        }
        break;

    case WM_CLOSE:
        // 关闭窗口并将焦点设置回父窗口
        HWND hParent = GetParent(hwnd);
        if (hParent != NULL)
        {
            SetForegroundWindow(hParent);
            SetFocus(hParent);
        }
        DestroyWindow(hwnd);
        break;

    case WM_DESTROY:
        hConfigWindow = NULL;
        break;

    default:
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
    return 0;
}

// 显示配置窗口
void ShowConfigWindow(HWND hwndParent)
{
    if (hConfigWindow == NULL)
    {
        // 注册配置窗口类
        WNDCLASSEX wc = {0};
        wc.cbSize = sizeof(WNDCLASSEX);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = ConfigWindowProc;
        wc.hInstance = hInst;
        wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        wc.lpszClassName = L"ConfigWindow";

        static BOOL classRegistered = FALSE;
        if (!classRegistered)
        {
            if (!RegisterClassEx(&wc))
            {
                MessageBox(hwndParent, L"无法注册配置窗口类", L"错误", MB_OK | MB_ICONERROR);
                return;
            }
            classRegistered = TRUE;
        }

        // 创建配置窗口
        hConfigWindow = CreateWindowEx(
            0,
            L"ConfigWindow",
            L"配置",
            WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
            CW_USEDEFAULT, CW_USEDEFAULT,
            600, 400,
            hwndParent,
            NULL,
            hInst,
            NULL
        );

        if (hConfigWindow == NULL)
        {
            MessageBox(hwndParent, L"无法创建配置窗口", L"错误", MB_OK | MB_ICONERROR);
            return;
        }

        // 显示窗口
        ShowWindow(hConfigWindow, SW_SHOW);
        UpdateWindow(hConfigWindow);
    }
    else
    {
        // 窗口已存在，显示它
        ShowWindow(hConfigWindow, SW_SHOW);
        SetForegroundWindow(hConfigWindow);
    }
}