#include <Windows.h>
#include <wbemidl.h>
#include <comdef.h> 
#include <eh.h>
#include <string>
#include <thread>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <chrono>
#include "keyauth/skStr.h"
#include "keyauth/auth.hpp"
#include "keyauth/utils.hpp"
#include "source/configs/configs.hpp"
#include <Psapi.h>
#include <TlHelp32.h>
#include "keyauth/Haze.h"
#include "source/Engine/CheatEntry.hpp"
#include "source/systemtray.hpp"
#include "source/auth/auth.h"
#include "source/storage/Globals.hpp"

using namespace KeyAuth;

void PrintLog(const std::string& level, const std::string& message) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    
    // Get current time
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    
    std::tm tm_buf;
    localtime_s(&tm_buf, &time_t);
    
    std::ostringstream timestamp;
    timestamp << std::put_time(&tm_buf, "%Y-%m-%d %H:%M:%S");
    timestamp << "." << std::setfill('0') << std::setw(3) << ms.count();
    
    // Helper function to print string with typing animation
    auto typeString = [&](const std::string& str, WORD color) {
        SetConsoleTextAttribute(hConsole, color);
        for (char c : str) {
            std::cout << c;
            std::cout.flush();
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    };
    
    // Print timestamp in green with typing animation
    SetConsoleTextAttribute(hConsole, FOREGROUND_GREEN);
    std::cout << "[";
    typeString(timestamp.str(), FOREGROUND_GREEN);
    std::cout << "] ";
    
    // Print module identifier in red with typing animation
    SetConsoleTextAttribute(hConsole, FOREGROUND_RED);
    std::cout << "[";
    typeString("givenchy::release", FOREGROUND_RED);
    std::cout << "] ";
    
    // Print log level in green with typing animation
    SetConsoleTextAttribute(hConsole, FOREGROUND_GREEN);
    std::cout << "[";
    typeString(level, FOREGROUND_GREEN);
    std::cout << "] ";
    
    // Print message in white with typing animation
    typeString(message, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
    std::cout << std::endl;
}

bool shouldExit = false;
HWND g_ConsoleWindow = nullptr;
bool g_ConsoleVisible = true;
SystemTray* g_SystemTray = nullptr;

LRESULT CALLBACK ConsoleWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CLOSE:
            shouldExit = true;
            ExitProcess(0);
            return 0;
        case WM_DESTROY:
            shouldExit = true;
            ExitProcess(0);
            return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

HWND CreateHiddenWindow() {
    WNDCLASS wc = {};
    wc.lpfnWndProc = SystemTray::WindowProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"GivenchyTrayWindow";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    
    RegisterClass(&wc);
    
    return CreateWindow(
        L"GivenchyTrayWindow",
        L"Givenchy Tray",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        200, 200,
        nullptr, nullptr,
        GetModuleHandle(nullptr),
        nullptr
    );
}

int main() {
    SetConsoleTitleA("giv");
    
    g_ConsoleWindow = GetConsoleWindow();
    
    if (g_ConsoleWindow) {
        SetWindowLongPtr(g_ConsoleWindow, GWLP_WNDPROC, (LONG_PTR)ConsoleWindowProc);
    }
    
    CONSOLE_FONT_INFOEX cfi;
    cfi.cbSize = sizeof(cfi);
    cfi.nFont = 0;
    cfi.dwFontSize.X = 0;
    cfi.dwFontSize.Y = 12;
    cfi.FontFamily = FF_DONTCARE;
    cfi.FontWeight = FW_NORMAL;
    wcscpy_s(cfi.FaceName, L"Consolas");
    SetCurrentConsoleFontEx(GetStdHandle(STD_OUTPUT_HANDLE), FALSE, &cfi);
    
    std::string appdataPath = Engine::appdata_path();
    if (appdataPath.empty()) {
        PrintLog("error", "Failed to get AppData path!");
        return 1;
    }

    std::filesystem::path GivenchyPath = std::filesystem::path(appdataPath) / "Givenchy";
    try {
        std::filesystem::create_directories(GivenchyPath);
        std::filesystem::create_directories(GivenchyPath / "configs");
        std::filesystem::create_directories(GivenchyPath / "authentication");
    }
    catch (const std::exception& e) {
        PrintLog("error", "Failed to create directories: " + std::string(e.what()));
        return 1;
    }
    
    PrintLog("info", "checking authentication");
    
    if (!performAuthentication()) {
        PrintLog("error", "invalid: make a ticket");
        return 1;
    }

    PrintLog("info", "user: " + AuthManager::getUsername());
    
    std::thread gameInfoThread([]() {
        int attempts = 0;
        const int maxAttempts = 50;
        
        while (attempts < maxAttempts && storage::gameid == 0 && storage::placeid == 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            attempts++;
        }
        
        system("cls");
        
        if (storage::gameid != 0 || storage::placeid != 0) {
            PrintLog("info", "GameID: " + std::to_string(storage::gameid));
            PrintLog("info", "PlaceID: " + std::to_string(storage::placeid));
        } else {
            PrintLog("warn", "Waiting for game to load...");
        }
        
        if (storage::datamodel.address != 0) {
            std::ostringstream oss;
            oss << "DataModel: 0x" << std::hex << storage::datamodel.address;
            PrintLog("info", oss.str());
        }
        
        if (storage::workspace.address != 0) {
            std::ostringstream oss;
            oss << "Workspace: 0x" << std::hex << storage::workspace.address;
            PrintLog("info", oss.str());
        }
        
        if (storage::players.address != 0) {
            std::ostringstream oss;
            oss << "Players: 0x" << std::hex << storage::players.address;
            PrintLog("info", oss.str());
        }
    });
    gameInfoThread.detach();
    
    HWND trayWindow = CreateHiddenWindow();
    if (!trayWindow) {
        PrintLog("error", "Failed to create tray window!");
        return 1;
    }
    
    g_SystemTray = new SystemTray(trayWindow, GetModuleHandle(nullptr));
    
    g_SystemTray->SetCallbacks(
        []() {
        },
        []() {
        },
        []() {
            shouldExit = true;
        }
    );
    
    g_SystemTray->ShowTrayIcon();

    std::thread hideThread([]() {
        Sleep(3000);
        if (g_SystemTray) {
            g_SystemTray->HideConsole();
        }
    });
    hideThread.detach();
    
    std::thread engineThread([]() {
        Engine::Initializer();
    });
    
    std::thread authValidationThread([]() {
        while (!shouldExit) {
            Sleep(30000);
            if (!AuthManager::validateSession()) {
                PrintLog("error", "Authentication session expired! Exiting...");
                shouldExit = true;
                break;
            }
        }
    });
    
    std::thread consoleMonitorThread([]() {
        while (!shouldExit) {
            Sleep(100);
            if (g_ConsoleWindow && !IsWindow(g_ConsoleWindow)) {
                shouldExit = true;
                break;
            }
        }
    });
    
    SetConsoleCtrlHandler([](DWORD ctrlType) -> BOOL {
        if (ctrlType == CTRL_C_EVENT || ctrlType == CTRL_CLOSE_EVENT || ctrlType == CTRL_BREAK_EVENT) {
            shouldExit = true;
            ExitProcess(0);
            return TRUE;
        }
        return FALSE;
    }, TRUE);
    
    MSG msg;
    while (!shouldExit) {
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        Sleep(10);
    }
    
    if (g_SystemTray) {
        delete g_SystemTray;
        g_SystemTray = nullptr;
    }
    
    if (trayWindow) {
        DestroyWindow(trayWindow);
    }
    
    if (engineThread.joinable()) {
        engineThread.join();
    }
    
    if (authValidationThread.joinable()) {
        authValidationThread.join();
    }
    
    if (consoleMonitorThread.joinable()) {
        consoleMonitorThread.join();
    }
    
    return 0;
}

