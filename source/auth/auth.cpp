#include <iostream>
#include <string>
#include <thread>
#include <filesystem>
#include <Windows.h>
#include <fstream>
#include <chrono>
#include <atomic>
#include <conio.h>
#include "../../keyauth/auth.hpp"
#include "../../keyauth/utils.hpp"
#include "keyauth_config.h"
#include "../configs/configs.hpp"
#include "auth.h"

using namespace KeyAuth;

std::string getDecryptedName() {
    return KEYAUTH_APP_NAME;
}

std::string getDecryptedOwnerID() {
    return KEYAUTH_OWNER_ID;
}

std::string getDecryptedVersion() {
    return KEYAUTH_VERSION;
}

std::string getDecryptedURL() {
    return KEYAUTH_URL;
}

class SecureKeyAuth {
private:
    std::unique_ptr<KeyAuth::api> m_keyauth;
    std::string m_lastResponse;
    std::chrono::steady_clock::time_point m_lastValidation;
    uint32_t m_instanceMagic = 0xABCDEF00;

public:
    SecureKeyAuth() {
        try {
            std::string path = skCrypt("").decrypt();
            
            m_keyauth = std::make_unique<KeyAuth::api>(
                getDecryptedName(),
                getDecryptedOwnerID(),
                getDecryptedVersion(),
                getDecryptedURL(),
                path
            );
        }
        catch (const std::exception& e) {
            std::cout << skCrypt("Exception in SecureKeyAuth constructor: ").decrypt() << e.what() << std::endl;
            std::cout << skCrypt("Press any key to exit...").decrypt() << std::endl;
            _getch();
            exit(0xDEADBEEF);
        }
        catch (...) {
            std::cout << skCrypt("Unknown exception in SecureKeyAuth constructor!").decrypt() << std::endl;
            std::cout << skCrypt("Press any key to exit...").decrypt() << std::endl;
            _getch();
            exit(0xDEADBEEF);
        }
    }

    __forceinline bool initialize() {
        try {
            m_keyauth->init();
            
            if (!m_keyauth->response.success) {
                return false;
            }
            
            m_lastValidation = std::chrono::steady_clock::now();
            return true;
        }
        catch (const std::exception& e) {
            return false;
        }
        catch (...) {
            return false;
        }
    }

    __forceinline bool authenticateUser() {
        std::string appdataPath = Engine::appdata_path();
        if (appdataPath.empty()) {
            std::cout << skCrypt("Failed to get AppData path!").decrypt() << std::endl;
            return false;
        }
        
        std::string authDir = appdataPath + "/Givenchy/authentication";
        std::filesystem::create_directories(authDir);
        
        std::string authFilePath = authDir + "/auth.bin";

        if (std::filesystem::exists(authFilePath)) {
            std::ifstream authFile(authFilePath);
            std::string savedData;
            if (std::getline(authFile, savedData)) {
                size_t colonPos = savedData.find(':');
                if (colonPos != std::string::npos) {
                    std::string username = savedData.substr(0, colonPos);
                    std::string password = savedData.substr(colonPos + 1);
                    m_keyauth->login(username, password);
                    if (m_keyauth->response.success) {
                        return true;
                    }
                } else {
                    m_keyauth->license(savedData);
                    if (m_keyauth->response.success) {
                        return true;
                    }
                }
            }
            authFile.close();
        }

        system(skCrypt("cls").decrypt());
        
        std::string authHeader = skCrypt("--------Givenchy Authentication --------").decrypt();
        std::cout << authHeader << std::endl;
        std::cout << skCrypt("1. Login").decrypt() << std::endl;
        std::cout << skCrypt("2. Register").decrypt() << std::endl;
        std::cout << skCrypt("\n Select option (1-2): ").decrypt();

        std::string choice;
        std::getline(std::cin, choice);

        if (choice == "1") {
            return loginUser();
        }
        else if (choice == "2") {
            return registerUser();
        }
        else {
            std::cout << skCrypt("\n Invalid choice!").decrypt() << std::endl;
            Sleep(2000);
            return false;
        }
    }

    __forceinline bool loginUser() {
        system(skCrypt("cls").decrypt());
        
        std::string authHeader = skCrypt("--------Login --------").decrypt();
        std::cout << authHeader << std::endl;
        
        std::cout << skCrypt("Username: ").decrypt();
        std::string username;
        std::getline(std::cin, username);
        
        std::cout << skCrypt("Password: ").decrypt();
        std::string password;
        std::getline(std::cin, password);

        if (username.empty() || password.empty()) {
            std::cout << skCrypt("\n Username and password cannot be empty!").decrypt() << std::endl;
            Sleep(2000);
            return false;
        }

        m_keyauth->login(username, password);
        if (m_keyauth->response.success) {
            std::string appdataPath = Engine::appdata_path();
            if (!appdataPath.empty()) {
                std::string authDir = appdataPath + "/Givenchy/authentication";
                std::filesystem::create_directories(authDir);
                std::ofstream authFile(authDir + "/auth.bin");
                authFile << username << ":" << password;
                authFile.close();
            }
            return true;
        }
        else {
            std::cout << skCrypt("\n Login failed: ").decrypt() << m_keyauth->response.message << std::endl;
            Sleep(2000);
            return false;
        }
    }

    __forceinline bool registerUser() {
        system(skCrypt("cls").decrypt());
        
        std::string authHeader = skCrypt("--------Register --------").decrypt();
        std::cout << authHeader << std::endl;
        
        std::cout << skCrypt("Username: ").decrypt();
        std::string username;
        std::getline(std::cin, username);
        
        std::cout << skCrypt("Password: ").decrypt();
        std::string password;
        std::getline(std::cin, password);
        
        std::cout << skCrypt("License Key: ").decrypt();
        std::string licenseKey;
        std::getline(std::cin, licenseKey);

        if (username.empty() || password.empty() || licenseKey.empty()) {
            std::cout << skCrypt("\n Username, password, and license key are required!").decrypt() << std::endl;
            Sleep(2000);
            return false;
        }

        m_keyauth->regstr(username, password, licenseKey);
        if (m_keyauth->response.success) {
            std::cout << skCrypt("\n Registration successful! Logging in...").decrypt() << std::endl;
            Sleep(1000);
            
            m_keyauth->login(username, password);
            if (m_keyauth->response.success) {
                std::string appdataPath = Engine::appdata_path();
                if (!appdataPath.empty()) {
                    std::string authDir = appdataPath + "/Givenchy/authentication";
                    std::filesystem::create_directories(authDir);
                    std::ofstream authFile(authDir + "/auth.bin");
                    authFile << username << ":" << password;
                    authFile.close();
                }
                return true;
            }
            else {
                std::cout << skCrypt("\n Auto-login failed: ").decrypt() << m_keyauth->response.message << std::endl;
                Sleep(2000);
                return false;
            }
        }
        else {
            std::cout << skCrypt("\n Registration failed: ").decrypt() << m_keyauth->response.message << std::endl;
            Sleep(2000);
            return false;
        }
    }

    __forceinline bool loginWithLicense() {
        system(skCrypt("cls").decrypt());
        
        std::string authHeader = skCrypt("--------License Key Login --------").decrypt();
        std::cout << authHeader << std::endl;
        
        std::cout << skCrypt("Enter License Key: ").decrypt();
        std::string licenseKey;
        std::getline(std::cin, licenseKey);

        if (licenseKey.empty()) {
            std::cout << skCrypt("\n License key cannot be empty!").decrypt() << std::endl;
            Sleep(2000);
            return false;
        }

        m_keyauth->license(licenseKey);
        if (m_keyauth->response.success) {
            std::string appdataPath = Engine::appdata_path();
            if (!appdataPath.empty()) {
                std::string authDir = appdataPath + "/Givenchy/authentication";
                std::filesystem::create_directories(authDir);
                std::ofstream authFile(authDir + "/auth.bin");
                authFile << licenseKey;
                authFile.close();
            }
            return true;
        }
        else {
            std::cout << skCrypt("\n License key invalid: ").decrypt() << m_keyauth->response.message << std::endl;
            Sleep(2000);
            return false;
        }
    }

    __forceinline bool validateSession() {
        auto now = std::chrono::steady_clock::now();
        auto timeSinceCheck = std::chrono::duration_cast<std::chrono::seconds>(now - m_lastValidation).count();

        if (timeSinceCheck > 30) {
            m_keyauth->check();
            
            if (!m_keyauth->response.success) {
                return false;
            }
            
            m_lastValidation = now;
        }
        
        return true;
    }

    __forceinline std::string getUsername() const {
        return m_keyauth->user_data.username;
    }

    __forceinline std::vector<std::string> getSubscriptions() const {
        std::vector<std::string> subs;
        for (const auto& sub : m_keyauth->user_data.subscriptions) {
            subs.push_back(sub.name);
        }
        return subs;
    }

    __forceinline bool hasSubscription(const std::string& subName) const {
        for (const auto& sub : m_keyauth->user_data.subscriptions) {
            if (sub.name == subName) {
                return true;
            }
        }
        return false;
    }
};

static std::unique_ptr<SecureKeyAuth> g_secureAuth = nullptr;

bool performAuthentication() {
    g_secureAuth = std::make_unique<SecureKeyAuth>();
    
    if (!g_secureAuth->initialize()) {
        return false;
    }

    if (g_secureAuth->authenticateUser()) {
        return true;
    }

    return false;
}

SecureKeyAuth* getAuthInstance() {
    return g_secureAuth.get();
}

bool AuthManager::initialize() {
    return performAuthentication();
}

bool AuthManager::isAuthenticated() {
    if (!g_secureAuth) return false;
    return g_secureAuth->validateSession();
}

std::string AuthManager::getUsername() {
    if (!g_secureAuth) return "";
    return g_secureAuth->getUsername();
}

std::vector<std::string> AuthManager::getSubscriptions() {
    if (!g_secureAuth) return {};
    return g_secureAuth->getSubscriptions();
}

bool AuthManager::hasSubscription(const std::string& subName) {
    if (!g_secureAuth) return false;
    return g_secureAuth->hasSubscription(subName);
}

bool AuthManager::validateSession() {
    if (!g_secureAuth) return false;
    return g_secureAuth->validateSession();
}
