#pragma once
#include <string>
#include <vector>
#include <memory>

class SecureKeyAuth;


bool performAuthentication();
SecureKeyAuth* getAuthInstance();

class AuthManager {
public:
    static bool initialize();
    static bool isAuthenticated();
    static std::string getUsername();
    static std::vector<std::string> getSubscriptions();
    static bool hasSubscription(const std::string& subName);
    static bool validateSession();
};
