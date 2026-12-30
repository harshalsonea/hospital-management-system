/*
 * ============================================================================
 * PROJECT     : ADVANCED HOSPITAL MANAGEMENT SYSTEM
 * TEAM        : GROUP 2 - HOSPITAL OPERATIONS
 * FILE        : dashboard.c
 * MODULE      : CENTRAL MAIN DASHBOARD LAUNCHER
 * LANGUAGE    : C (Win32 API - Unicode)
 * PLATFORM    : Windows (TDM-GCC / MSYS2 / MinGW / MSVC)
 * ============================================================================
 * DESCRIPTION :
 *     Central graphical launcher for the six independently compiled Hospital
 *     Management System GUI modules. Each module executable is located
 *     relative to this dashboard binary and inherits the database environment
 *     variables.
 *
 * COMPILATION (PowerShell / GCC) :
 *     gcc dashboard.c -o dashboard.exe -mwindows -luser32 -lgdi32
 * ============================================================================
 */

#ifndef UNICODE
#define UNICODE
#endif

#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <wchar.h>
#include <stdio.h>

/* ============================================================================
 * CONSTANTS & LAYOUT CONFIGURATION
 * ============================================================================ */

#define DASHBOARD_CLASS        L"HospitalMainDashboard"
#define DASHBOARD_TITLE        L"Hospital Management - Main Dashboard"

#define WIN_WIDTH              720
#define WIN_HEIGHT             530

#define MODULE_COUNT           6
#define GRID_COLS              2
#define GRID_START_X           30
#define GRID_START_Y           100
#define GRID_STEP_X            330
#define GRID_STEP_Y            85
#define BTN_WIDTH              310
#define BTN_HEIGHT             65

#define ENV_DB_USER            L"HOSPITAL_DB_USER"
#define ENV_DB_PASSWORD        L"HOSPITAL_DB_PASSWORD"

enum ControlIDs {
    ID_BTN_MODULE_BASE = 100,
    ID_BTN_EXIT        = 200
};

/* ============================================================================
 * MODULE REGISTRY & GLOBAL STATE
 * ============================================================================ */

typedef struct {
    const wchar_t *name;
    const wchar_t *exe;
} ModuleInfo;

static const ModuleInfo g_modules[MODULE_COUNT] = {
    { L"Doctor Management",     L"doctor_gui.exe"     },
    { L"Department Management", L"department_gui.exe" },
    { L"Room Management",       L"room_gui.exe"       },
    { L"Bed Management",        L"bed_gui.exe"        },
    { L"Admission Management",  L"admission_gui.exe"  },
    { L"Emergency Management",  L"emergency_gui.exe"  }
};

static HFONT g_font = NULL;

/* ============================================================================
 * HELPER FUNCTIONS
 * ============================================================================ */

/*
 * Locate module executable beside this dashboard binary and launch it
 * as a child process inheriting the database environment variables.
 */
static void launchModule(HWND owner, int index) {
    if (index < 0 || index >= MODULE_COUNT) {
        return;
    }

    wchar_t dir[MAX_PATH];
    wchar_t path[MAX_PATH];

    DWORD len = GetModuleFileNameW(NULL, dir, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        MessageBoxW(owner, L"Cannot locate dashboard folder.", L"Error", MB_ICONERROR);
        return;
    }

    wchar_t *slash = wcsrchr(dir, L'\\');
    if (slash == NULL) {
        return;
    }
    *slash = L'\0';

    if (wcslen(dir) + wcslen(g_modules[index].exe) + 2 > MAX_PATH) {
        MessageBoxW(owner, L"Module path exceeds MAX_PATH.", L"Error", MB_ICONERROR);
        return;
    }

    wcscpy(path, dir);
    wcscat(path, L"\\");
    wcscat(path, g_modules[index].exe);

    DWORD attrs = GetFileAttributesW(path);
    if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY)) {
        MessageBoxW(owner, path, L"Module executable not found", MB_ICONERROR);
        return;
    }

    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    ZeroMemory(&pi, sizeof(pi));
    si.cb = sizeof(si);

    if (!CreateProcessW(path, NULL, NULL, NULL, FALSE, 0, NULL, dir, &si, &pi)) {
        wchar_t errMsg[256];
        _snwprintf(errMsg, 256, L"Unable to start module.\nWindows Error: %lu", GetLastError());
        errMsg[255] = L'\0';
        MessageBoxW(owner, errMsg, L"Error", MB_ICONERROR);
        return;
    }

    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
}

/*
 * Create a native Unicode child control and apply the shared GUI font.
 */
static HWND createControl(
    HWND parent,
    const wchar_t *cls,
    const wchar_t *text,
    DWORD style,
    int x,
    int y,
    int w,
    int h,
    int id
) {
    HWND ctrl = CreateWindowW(
        cls,
        text,
        WS_CHILD | WS_VISIBLE | style,
        x, y, w, h,
        parent,
        (HMENU)(INT_PTR)id,
        GetModuleHandleW(NULL),
        NULL
    );

    if (ctrl != NULL && g_font != NULL) {
        SendMessageW(ctrl, WM_SETFONT, (WPARAM)g_font, TRUE);
    }

    return ctrl;
}

/*
 * Center the dashboard window on the primary screen.
 */
static void centerWindow(HWND hwnd) {
    RECT rc;
    if (!GetWindowRect(hwnd, &rc)) {
        return;
    }

    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    SetWindowPos(hwnd, NULL, x > 0 ? x : 0, y > 0 ? y : 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

/* ============================================================================
 * WINDOW PROCEDURE
 * ============================================================================ */

static LRESULT CALLBACK dashboardProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE: {
            g_font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

            createControl(hwnd, L"STATIC", L"HOSPITAL MANAGEMENT SYSTEM",
                          SS_CENTER, 20, 20, 660, 30, 0);

            createControl(hwnd, L"STATIC", L"GROUP 2 | Hospital Operations",
                          SS_CENTER, 20, 55, 660, 25, 0);

            for (int i = 0; i < MODULE_COUNT; i++) {
                int x = GRID_START_X + (i % GRID_COLS) * GRID_STEP_X;
                int y = GRID_START_Y + (i / GRID_COLS) * GRID_STEP_Y;

                createControl(hwnd, L"BUTTON", g_modules[i].name,
                              WS_TABSTOP, x, y, BTN_WIDTH, BTN_HEIGHT,
                              ID_BTN_MODULE_BASE + i);
            }

            createControl(hwnd, L"BUTTON", L"Exit Application",
                          WS_TABSTOP, 190, 375, 320, 45, ID_BTN_EXIT);

            createControl(hwnd, L"STATIC", L"Educational Demonstration | Group 2",
                          SS_CENTER, 20, 445, 660, 25, 0);
            return 0;
        }

        case WM_COMMAND: {
            if (HIWORD(wp) == BN_CLICKED) {
                int id = LOWORD(wp);
                if (id >= ID_BTN_MODULE_BASE && id < ID_BTN_MODULE_BASE + MODULE_COUNT) {
                    launchModule(hwnd, id - ID_BTN_MODULE_BASE);
                } else if (id == ID_BTN_EXIT) {
                    DestroyWindow(hwnd);
                }
            }
            return 0;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(hwnd, msg, wp, lp);
}

/* ============================================================================
 * APPLICATION ENTRY POINT
 * ============================================================================ */

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command, int show) {
    (void)previous;
    (void)command;

    if (!GetEnvironmentVariableW(ENV_DB_USER, NULL, 0) ||
        !GetEnvironmentVariableW(ENV_DB_PASSWORD, NULL, 0)) {
        MessageBoxW(
            NULL,
            L"Set HOSPITAL_DB_USER and HOSPITAL_DB_PASSWORD in PowerShell first.",
            L"Database configuration",
            MB_ICONERROR
        );
        return 1;
    }

    WNDCLASSW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc   = dashboardProc;
    wc.hInstance     = instance;
    wc.lpszClassName = DASHBOARD_CLASS;
    wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);

    if (!RegisterClassW(&wc)) {
        return 1;
    }

    HWND hwnd = CreateWindowW(
        DASHBOARD_CLASS,
        DASHBOARD_TITLE,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        WIN_WIDTH,
        WIN_HEIGHT,
        NULL,
        NULL,
        instance,
        NULL
    );

    if (hwnd == NULL) {
        return 1;
    }

    centerWindow(hwnd);
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg;
    int result;
    while ((result = GetMessageW(&msg, NULL, 0, 0)) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return (result == -1) ? 1 : 0;
}