#include "systemtray.hpp"
#include <iostream>

// Define the icon resource ID
#define IDI_APP_ICON 101

SystemTray* SystemTray::instance = nullptr;

SystemTray::SystemTray(HWND window, HINSTANCE hInstance) : hwnd(window), isVisible(true) {
    instance = this;

    ZeroMemory(&nid, sizeof(NOTIFYICONDATA));
    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_USER + 1;
    
    nid.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_APP_ICON));
    if (!nid.hIcon) {
        nid.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    }
    
    wcscpy_s(nid.szTip, L"Givenchy Console");

    hMenu = CreatePopupMenu();
    AppendMenu(hMenu, MF_STRING, 1001, L"Show Console");
    AppendMenu(hMenu, MF_STRING, 1002, L"Hide Console");
    AppendMenu(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenu(hMenu, MF_STRING, 1003, L"Exit");

    g_ConsoleWindow = GetConsoleWindow();
}

SystemTray::~SystemTray() {
    Shell_NotifyIcon(NIM_DELETE, &nid);
    if (hMenu) {
        DestroyMenu(hMenu);
    }
}

void SystemTray::SetCallbacks(std::function<void()> showCallback, 
                            std::function<void()> hideCallback, 
                            std::function<void()> exitCallback) {
    onShow = showCallback;
    onHide = hideCallback;
    onExit = exitCallback;
}

void SystemTray::ShowTrayIcon() {
    Shell_NotifyIcon(NIM_ADD, &nid);
}

void SystemTray::HideTrayIcon() {
    Shell_NotifyIcon(NIM_DELETE, &nid);
}

void SystemTray::UpdateTrayIcon() {
    Shell_NotifyIcon(NIM_MODIFY, &nid);
}

void SystemTray::ShowContextMenu() {
    POINT pt;
    GetCursorPos(&pt);

    SetForegroundWindow(hwnd);

    EnableMenuItem(hMenu, 1001, g_ConsoleVisible ? MF_DISABLED : MF_ENABLED);
    EnableMenuItem(hMenu, 1002, g_ConsoleVisible ? MF_ENABLED : MF_DISABLED);
    
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
    
    PostMessage(hwnd, WM_NULL, 0, 0);
}

void SystemTray::ToggleVisibility() {
    if (g_ConsoleVisible) {
        HideConsole();
    } else {
        ShowConsole();
    }
}

void SystemTray::ShowConsole() {
    if (g_ConsoleWindow) {
        ShowWindow(g_ConsoleWindow, SW_SHOW);
        SetForegroundWindow(g_ConsoleWindow);
        g_ConsoleVisible = true;
        if (onShow) onShow();
    }
}

void SystemTray::HideConsole() {
    if (g_ConsoleWindow) {
        ShowWindow(g_ConsoleWindow, SW_HIDE);
        g_ConsoleVisible = false;
        if (onHide) onHide();
    }
}

void SystemTray::ExitApplication() {
    if (onExit) onExit();
    ExitProcess(0);
}

LRESULT CALLBACK SystemTray::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_USER + 1:
            switch (lParam) {
                case WM_RBUTTONUP:
                    if (instance) {
                        instance->ShowContextMenu();
                    }
                    break;
                case WM_LBUTTONDBLCLK:
                    if (instance) {
                        instance->ToggleVisibility();
                    }
                    break;
            }
            break;
            
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case 1001: // Show Console
                    if (instance) {
                        instance->ShowConsole();
                    }
                    break;
                case 1002: // Hide Console
                    if (instance) {
                        instance->HideConsole();
                    }
                    break;
                case 1003: // Exit
                    if (instance) {
                        instance->ExitApplication();
                    }
                    break;
            }
            break;
            
        case WM_DESTROY:
            PostQuitMessage(0);
            break;
    }
    
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}
