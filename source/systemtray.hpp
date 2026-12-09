#pragma once
#include <Windows.h>
#include <shellapi.h>
#include <string>
#include <functional>

class SystemTray {
private:
    NOTIFYICONDATA nid;
    HWND hwnd;
    HMENU hMenu;
    bool isVisible;
    std::function<void()> onShow;
    std::function<void()> onHide;
    std::function<void()> onExit;

public:
    SystemTray(HWND window, HINSTANCE hInstance);
    ~SystemTray();

    void SetCallbacks(std::function<void()> showCallback, 
                     std::function<void()> hideCallback, 
                     std::function<void()> exitCallback);
    
    void ShowTrayIcon();
    void HideTrayIcon();
    void UpdateTrayIcon();
    void ShowContextMenu();
    void ToggleVisibility();
    void ShowConsole();
    void HideConsole();
    void ExitApplication();
    
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    static SystemTray* instance;
};

extern HWND g_ConsoleWindow;
extern bool g_ConsoleVisible;
extern SystemTray* g_SystemTray;
