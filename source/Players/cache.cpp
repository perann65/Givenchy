#include <windows.h> 
#include <TlHelp32.h> 
#include <string> 
#include <iostream> 
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <filesystem>
#include <fstream>
#include <wininet.h>
#include <ShlObj.h>
#include <functional>
#include "../mem_module/memory.hpp"
#include "../storage/Globals.hpp"
#include "../../overlay/xorstr/xorstr.hpp"
#include "offsets.hpp"

void syncList22(std::vector<Engine::WorkSpaceInstance>& oldList, const std::vector<Engine::WorkSpaceInstance>& newList) {
    ::SetThreadPriority(::GetCurrentThread(), 0x80);
    if (newList.empty()) return;
    std::unordered_map<uintptr_t, Engine::WorkSpaceInstance> newEntitiesMap;
    for (const auto& entity : newList)
        newEntitiesMap[entity.address] = entity;
    oldList.erase(
        std::remove_if(oldList.begin(), oldList.end(),
            [&newEntitiesMap](const Engine::WorkSpaceInstance& item) {
                return newEntitiesMap.find(item.address) == newEntitiesMap.end();
            }),
        oldList.end()
    );
    for (const auto& entity : newList) {
        auto it = std::find_if(oldList.begin(), oldList.end(),
            [&entity](const Engine::WorkSpaceInstance& item) {
                if (item.address == entity.address)
                    return  item.address == entity.address;
            });
        if (it != oldList.end())
            *it = entity;
        else
            oldList.push_back(entity);
    }
}
std::vector<Engine::Instance> FrontLinesGetPlayers()
{
    std::vector<Engine::Instance> returnplayers;
    if (!globals::frontlineteamcheck) {

        for (Engine::Instance playermodel : storage::workspace.GetChildren())
        {
            if (playermodel.GetName() != "soldier_model")
                continue;
            returnplayers.push_back(playermodel);
        }
    }
    else
    {
        for (Engine::Instance playermodel : storage::workspace.GetChildren())
        {
            if (playermodel.GetName() != "soldier_model")
                continue;
            if (playermodel.FindFirstChild("friendly_marker").address)
                continue;
            returnplayers.push_back(playermodel);
        }
    }
    return returnplayers;
}

std::vector<Engine::Instance> getBlackhawkRescuePlayers() {
    auto folder = storage::workspace;

    std::vector<Engine::Instance> targetPlayers;

    for (Engine::Instance& player : folder.GetChildren()) {
        if (player.GetName() == "Male") {
            targetPlayers.push_back(player);
        }
    }

    return targetPlayers;
}

std::vector<Engine::Instance> getWildWestPlayers() {
    auto folder = storage::workspace.FindFirstChild("WORKSPACE_Entities").FindFirstChild("Players");

    std::vector<Engine::Instance> targetPlayers;

    for (Engine::Instance& player : folder.GetChildren()) {
        targetPlayers.push_back(player);
    }

    return targetPlayers;
}

Engine::Instance PhantomForcesGetTeam(Engine::Instance PlayerModel)
{
    auto folder = PlayerModel.FindFirstChildOfClass("Folder");
    if (!folder.address) {
        return storage::datamodel.FindFirstChildOfClass("Teams").FindFirstChild("Ghosts");
    }

    for (auto& child : folder.GetChildren()) {
        if (child.GetColor3() == 0x5A4B36) {
            return storage::datamodel.FindFirstChildOfClass("Teams").FindFirstChild("Phantoms");
        }
    }

    return storage::datamodel.FindFirstChildOfClass("Teams").FindFirstChild("Ghosts");
}

std::vector <Engine::Instance> getAftermathPlayers() {
    std::vector<Engine::Instance> targetPlayers;

    Engine::Instance players = storage::workspace.FindFirstChild("Characters");
    bool first = false;

    for (Engine::Instance& player : players.GetChildren()) {
        if (!first) {
            first = true;
            continue;
        }
        targetPlayers.push_back(player);
    }

    return targetPlayers;
}

std::vector <Engine::Instance> getDeadlinePlayers() {
    std::vector<Engine::Instance> targetPlayers;

    Engine::Instance players = storage::workspace.FindFirstChild("characters");

    for (Engine::Instance& player : players.GetChildren()) {
        targetPlayers.push_back(player);
    }
    
    return targetPlayers;
}

std::vector <Engine::Instance> getRiotfallPlayers() {
    std::vector<Engine::Instance> targetPlayers;

    Engine::Instance players = storage::workspace.FindFirstChild("Characters");

    for (Engine::Instance& player : players.GetChildren()) {
        targetPlayers.push_back(player);
    }

    return targetPlayers;
}

std::vector <Engine::Instance> getTridentSurvivalPlayers() {
    std::vector<Engine::Instance> targetPlayers;

    std::vector<Engine::Instance> items = storage::workspace.GetChildren();

    for (Engine::Instance item : items) {
        if (item.GetClass() != "Model") {
            continue;
        }

        if (item.FindFirstChild("HumanoidRootPart").address != 0) {
            targetPlayers.push_back(item);
        }
    }

    return targetPlayers;
}
std::vector <Engine::Instance> getLoneSurvivalPlayers() {
    std::vector<Engine::Instance> targetPlayers;

    std::vector<Engine::Instance> items = storage::workspace.FindFirstChild("Players").GetChildren();

    for (Engine::Instance item : items) {
        targetPlayers.push_back(item);
    }

    return targetPlayers;
}

std::vector<Engine::Instance> bbGetPlayers()
{
    std::vector<Engine::Instance> targetPlayers;

    if (!globals::badbuisnessteamcheck) {
        auto charactersFolder = storage::workspace.FindFirstChild("Characters");
        if (charactersFolder.address != 0) {
            for (auto& character : charactersFolder.GetChildren()) {
                targetPlayers.push_back(character);

                auto characterChildren = character.GetChildren();
                for (auto& child : characterChildren) {
                    targetPlayers.push_back(child);
                }
            }
        }
    }
    else {
        auto localEntity = storage::players.GetLocalPlayer();
        auto playerGui = localEntity.FindFirstChild("PlayerGui");
        if (playerGui.address != 0) {
            for (auto& child : playerGui.GetChildren()) {
                if (child.GetClass() == "Highlight") {
                    auto adornee = child.Adornee();
                    if (adornee.address != 0) {
                        bool alreadyAdded = false;
                        for (const auto& player : targetPlayers) {
                            if (player.address == adornee.address) {
                                alreadyAdded = true;
                                break;
                            }
                        }
                        if (!alreadyAdded) {
                            targetPlayers.push_back(adornee);
                        }
                    }
                }
            }
        }
    }

    return targetPlayers;
}
void DetectWeather() {
    if (storage::workspace.address == 0) {
        std::cout << "Workspace invalid\n";
        return;
    }


    Engine::Instance weatherClient = storage::workspace.FindFirstChild("WeatherClient");
    if (weatherClient.address == 0) {
        std::cout << "WeatherClient not found\n";
        return;
    }

    std::cout << "WeatherClient found at " << weatherClient.GetName() << "\n";


    Engine::Instance activeModule = weatherClient.FindFirstChild("ActiveModuleName");
    if (activeModule.address != 0) {
        std::cout << "Found active weather module: " << activeModule.GetName() << "\n";
    }
}
Engine::Instance IndexToBodyPart(Engine::Instance body, int index)
{
    std::vector< Engine::Instance> childrenVector;
    for (auto& object : body.GetChildren()) {
        childrenVector.push_back(object);
    }
    if (index < childrenVector.size()) {
        return childrenVector[index];
    }
    return  Engine::Instance();
}
namespace Engine {

    int Instance::fetchPlayer(std::uint64_t address) const {
        return mem::read<int>(address);
    }
    std::atomic<bool> running{ true };
    std::mutex cachedPlayersMutex;
    static std::unordered_map<uintptr_t, Engine::PlayerIns> g_entityMapCache;
    static std::unordered_set<uintptr_t> g_knownAddresses;
    static std::unordered_map<std::string, Engine::Instance> g_cachedChildren;
    static std::vector<Engine::PlayerIns> g_tempPlayers;
    static constexpr size_t MAX_PLAYERS = 200;
    static constexpr size_t MAX_KNOWN_ADDRESSES = 500;
    static constexpr size_t MAX_CACHED_CHILDREN = 100;
    static std::atomic<int> g_cleanupCounter{ 0 };
    static constexpr int CLEANUP_INTERVAL = 1000; 
    void InitializeGlobalCaches() {
        g_entityMapCache.reserve(MAX_PLAYERS);
        g_knownAddresses.reserve(MAX_KNOWN_ADDRESSES);
        g_cachedChildren.reserve(MAX_CACHED_CHILDREN);
        g_tempPlayers.reserve(MAX_PLAYERS);
    }
    void PeriodicCleanup() {
        g_cleanupCounter++;
        if (g_cleanupCounter % CLEANUP_INTERVAL == 0) {
            if (g_knownAddresses.size() > MAX_KNOWN_ADDRESSES) {
                g_knownAddresses.clear();
                g_knownAddresses.reserve(MAX_KNOWN_ADDRESSES);
            }
            if (g_entityMapCache.size() > MAX_PLAYERS) {
                g_entityMapCache.clear();
                g_entityMapCache.reserve(MAX_PLAYERS);
            }
            g_cachedChildren.clear(); 
            g_cachedChildren.reserve(MAX_CACHED_CHILDREN);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }
    void syncList(std::vector<Engine::PlayerIns>& oldList, const std::vector<Engine::PlayerIns>& newList) {
        ::SetThreadPriority(::GetCurrentThread(), THREAD_PRIORITY_NORMAL); 

        if (newList.empty()) {
            oldList.clear();
            return;
        }
        g_entityMapCache.clear();
        for (const auto& entity : newList) {
            g_entityMapCache[entity.address] = entity;
        }
        oldList.erase(
            std::remove_if(oldList.begin(), oldList.end(),
                [](const Engine::PlayerIns& item) {
                    return g_entityMapCache.find(item.address) == g_entityMapCache.end();
                }),
            oldList.end()
        );
        for (const auto& entity : newList) {
            auto it = std::find_if(oldList.begin(), oldList.end(),
                [&entity](const Engine::PlayerIns& item) {
                    return item.address == entity.address;
                });
            if (it != oldList.end())
                *it = entity;
            else
                oldList.push_back(entity);
        }
    }

    bool isOnScreen(const Engine::PlayerIns& player) {
        auto dimensions = storage::visualengine.GetDimensions();
        auto playerPosition = player.character.GetPartPos();
        auto screenPosition = Engine::WorldToScreen(playerPosition, dimensions, storage::visualengine.GetViewMatrix());

        return (screenPosition.x >= 0 && screenPosition.x <= dimensions.x) &&
            (screenPosition.y >= 0 && screenPosition.y <= dimensions.y);
    }
    void Instance::updatePlayers() {
        InitializeGlobalCaches();

        auto& entityPool = storage::players;

        storage::camera = storage::workspace.FindFirstChild("Camera");
        storage::mouse_service = storage::game.FindFirstChild("MouseService").address;

        Sleep(3);
        auto mainUpdateLoop = [&]() {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_NORMAL);

            while (running) {
                PeriodicCleanup();
                g_tempPlayers.clear();

                if (!storage::players.address) {
                    storage::player_cache.clear();
                    std::this_thread::sleep_for(std::chrono::milliseconds(200));
                    continue;
                }

                if (storage::gameid == 1168263273) { // bad buisness
                    for (Engine::Instance PlayerModel : bbGetPlayers()) {
                        if (PlayerModel.GetClass() != "Model") continue;

                        Engine::PlayerIns plr;
                        plr.address = PlayerModel.address;
                        plr.name = PlayerModel.GetName();

                        Engine::Instance body = PlayerModel.FindFirstChild("Body");
                        if (!body.address) continue;
                        g_cachedChildren.clear();
                        for (auto& child : body.GetChildren()) {
                            g_cachedChildren[child.GetName()] = child;
                        }
                        auto headIt = g_cachedChildren.find("Head");
                        if (headIt != g_cachedChildren.end() && headIt->second.address) {
                            plr.head = headIt->second;
                            plr.headPos = plr.head.GetPartPos();
                            plr.headSize = plr.head.GetSize();
                        }

                        auto abdomenIt = g_cachedChildren.find("Abdomen");
                        if (abdomenIt != g_cachedChildren.end() && abdomenIt->second.address) {
                            plr.rootPart = abdomenIt->second;
                            plr.rootpartpos = plr.rootPart.GetPartPos();
                            plr.rootPartSize = plr.rootPart.GetSize();
                        }

                        auto chestIt = g_cachedChildren.find("Chest");
                        if (chestIt != g_cachedChildren.end() && chestIt->second.address) {
                            plr.humanoid = chestIt->second;
                            plr.upperTorsoPos = plr.humanoid.GetPartPos();
                            plr.upperTorsoSize = plr.humanoid.GetSize();
                        }
                        auto leftArmIt = g_cachedChildren.find("LeftArm");
                        if (leftArmIt != g_cachedChildren.end() && leftArmIt->second.address) {
                            plr.leftArm = leftArmIt->second;
                            plr.leftUpperArmPos = plr.leftArm.GetPartPos();
                            plr.leftUpperArmSize = plr.leftArm.GetSize();
                        }

                        auto rightArmIt = g_cachedChildren.find("RightArm");
                        if (rightArmIt != g_cachedChildren.end() && rightArmIt->second.address) {
                            plr.rightArm = rightArmIt->second;
                            plr.rightUpperArmPos = plr.rightArm.GetPartPos();
                            plr.rightUpperArmSize = plr.rightArm.GetSize();
                        }
                        auto leftLegIt = g_cachedChildren.find("LeftLeg");
                        if (leftLegIt != g_cachedChildren.end() && leftLegIt->second.address) {
                            plr.leftUpperLeg = leftLegIt->second;
                            plr.leftUpperLegPos = plr.leftUpperLeg.GetPartPos();
                            plr.leftUpperLegSize = plr.leftUpperLeg.GetSize();
                        }

                        auto rightLegIt = g_cachedChildren.find("RightLeg");
                        if (rightLegIt != g_cachedChildren.end() && rightLegIt->second.address) {
                            plr.rightUpperLeg = rightLegIt->second;
                            plr.rightUpperLegPos = plr.rightUpperLeg.GetPartPos();
                            plr.rightUpperLegSize = plr.rightUpperLeg.GetSize();
                        }
                        auto neckIt = g_cachedChildren.find("Neck");
                        if (neckIt != g_cachedChildren.end()) plr.neck = neckIt->second;

                        auto hipsIt = g_cachedChildren.find("Hips");
                        if (hipsIt != g_cachedChildren.end()) plr.rootJoint = hipsIt->second;
                        Engine::Instance healthObj = PlayerModel.FindFirstChild("Health");
                        if (healthObj.address) {
                            plr.health = healthObj.DoubleValue();
                            Engine::Instance maxHealthObj = healthObj.FindFirstChild("MaxHealth");
                            if (maxHealthObj.address) {
                                plr.maxhealth = maxHealthObj.DoubleValue();
                            }
                        }

                        Engine::Instance backpack = PlayerModel.FindFirstChild("Backpack");
                        if (backpack.address) {
                            plr.tool = backpack.FindFirstChild("Primary");
                            plr.currentToolName = plr.tool.address ? plr.tool.GetName() : "[NONE]";
                        }

                        plr.team = storage::players.GetLocalPlayer().GetTeam();

                        uintptr_t localPlayerCheck = mem::read<uintptr_t>(PlayerModel.address + Offsets::Player::LocalPlayer);
                        if (localPlayerCheck) {
                            storage::localplayer = plr;
                        }

                        g_tempPlayers.push_back(std::move(plr)); 
                        g_knownAddresses.insert(plr.address);
                    }
                }
                else if (storage::gameid == 5286749994) {
                    auto players = getAftermathPlayers();

                    for (auto& player : players) {
                        Engine::PlayerIns plr{};
                        plr.address = player.address;
                        plr.name = player.GetName();

                        for (auto& part : player.GetChildren()) {
                            std::string name = part.GetName();

                            if (name == "Head") {
                                plr.head = part;
                            }
                            if (name == "Torso") plr.upperTorso = part;
                            if (name == "LowerTorso") plr.lowerTorso = part;
                            if (name == "LeftLowerArm") plr.leftLowerArm = part;
                            if (name == "LeftUpperArm") plr.leftUpperArm = part;
                            if (name == "LeftHand") plr.leftHand = part;
                            if (name == "LeftLowerLeg") plr.leftLowerLeg = part;
                            if (name == "LeftUpperLeg") plr.leftUpperLeg = part;
                            if (name == "LeftFoot") plr.leftFoot = part;
                            if (name == "RightLowerArm") plr.rightLowerArm = part;
                            if (name == "RightUpperArm") plr.rightUpperArm = part;
                            if (name == "RightHand") plr.rightHand = part;
                            if (name == "RightLowerLeg") plr.rightLowerLeg = part;
                            if (name == "RightUpperLeg") plr.rightUpperLeg = part;
                            if (name == "RightFoot") plr.rightFoot = part;
                            if (name == "Root") plr.rootPart = part;
                        }

                        g_tempPlayers.push_back(std::move(plr));
                        g_knownAddresses.insert(plr.address);
                    }

                    std::lock_guard<std::mutex> lock(cachedPlayersMutex);
                    syncList(storage::player_cache, g_tempPlayers);
                }
                else if (storage::gameid == 2132866904) { // frontline
                    for (Engine::Instance PlayerModel : FrontLinesGetPlayers()) {
                        Engine::PlayerIns plr;
                        plr.address = PlayerModel.address;
                        plr.name = PlayerModel.GetName();

                        g_cachedChildren.clear();
                        for (auto& child : PlayerModel.GetChildren()) {
                            g_cachedChildren[child.GetName()] = child;
                        }
                        plr.head = g_cachedChildren["TPVBodyVanillaHead"];
                        plr.rootPart = g_cachedChildren["TPVBodyVanillaTorsoFront"];
                        plr.leftUpperArm = g_cachedChildren["TPVBodyVanillaArmL"];
                        plr.rightUpperArm = g_cachedChildren["TPVBodyVanillaArmR"];
                        plr.leftHand = g_cachedChildren["TPVBodyVanillaGloveL"];
                        plr.rightHand = g_cachedChildren["TPVBodyVanillaGloveR"];
                        plr.leftUpperLeg = g_cachedChildren["TPVBodyVanillaLegL"];
                        plr.rightUpperLeg = g_cachedChildren["TPVBodyVanillaLegR"];
                        plr.leftLowerLeg = g_cachedChildren["TPVBodyVanillaKneecapL"];
                        plr.rightLowerLeg = g_cachedChildren["TPVBodyVanillaKneecapR"];
                        plr.leftFoot = g_cachedChildren["TPVBodyVanillaShoesL"];
                        plr.rightFoot = g_cachedChildren["TPVBodyVanillaShoesR"];
                        plr.lowerTorso = g_cachedChildren["TPVBodyVanillaTorsoBack"];

                        plr.team = storage::players.GetLocalPlayer().GetTeam();

                        Engine::Instance healthObj = PlayerModel.FindFirstChild("Health");
                        if (healthObj.address) {
                            plr.health = healthObj.DoubleValue();
                            Engine::Instance maxHealthObj = healthObj.FindFirstChild("MaxHealth");
                            if (maxHealthObj.address) {
                                plr.maxhealth = maxHealthObj.DoubleValue();
                            }
                        }

                        Engine::Instance backpack = PlayerModel.FindFirstChild("Backpack");
                        if (backpack.address) {
                            plr.tool = backpack.FindFirstChild("Primary");
                            plr.currentToolName = plr.tool.address ? plr.tool.GetName() : "[NONE]";
                        }

                        g_tempPlayers.push_back(std::move(plr));
                        g_knownAddresses.insert(plr.address);
                    }
                }
                else if (storage::gameid == 1054526971) { // Blackhawk Rescue Mission 5
                    auto players = getBlackhawkRescuePlayers();

                    for (auto& player : players) {
                        Engine::PlayerIns plr{};
                        plr.address = player.address;
                        plr.name = player.GetName();

                        for (auto& part : player.GetChildren()) {
                            std::string name = part.GetName();

                            if (name == "Head") {
                                plr.head = part;
                            }
                            if (name == "Torso") plr.upperTorso = part;
                            if (name == "LowerTorso") plr.lowerTorso = part;
                            if (name == "LeftLowerArm") plr.leftLowerArm = part;
                            if (name == "LeftUpperArm") plr.leftUpperArm = part;
                            if (name == "LeftHand") plr.leftHand = part;
                            if (name == "LeftLowerLeg") plr.leftLowerLeg = part;
                            if (name == "LeftUpperLeg") plr.leftUpperLeg = part;
                            if (name == "LeftFoot") plr.leftFoot = part;
                            if (name == "RightLowerArm") plr.rightLowerArm = part;
                            if (name == "RightUpperArm") plr.rightUpperArm = part;
                            if (name == "RightHand") plr.rightHand = part;
                            if (name == "RightLowerLeg") plr.rightLowerLeg = part;
                            if (name == "RightUpperLeg") plr.rightUpperLeg = part;
                            if (name == "RightFoot") plr.rightFoot = part;
                            if (name == "Root") plr.rootPart = part;
                        }

                        g_tempPlayers.push_back(std::move(plr));
                        g_knownAddresses.insert(plr.address);
                    }

                    std::lock_guard<std::mutex> lock(cachedPlayersMutex);
                    syncList(storage::player_cache, g_tempPlayers);
                }
                else if (storage::gameid == 807930589) { // Wild West
                    auto players = getWildWestPlayers();

                    for (auto& player : players) {
                        Engine::PlayerIns plr{};
                        plr.address = player.address;
                        
                        Engine::Instance localPlayerCheck = Engine::Instance(mem::read<uintptr_t>(storage::players.address + Offsets::Player::LocalPlayer));
                        if (localPlayerCheck.address) {
                            storage::localplayer.name = localPlayerCheck.GetName();
                        }

                        std::string name = player.GetName();
                        if (name == storage::localplayer.name) continue;

                        plr.name = name;

                        for (auto& part : player.GetChildren()) {
                            std::string name = part.GetName();

                            if (name == "Head") {
                                plr.head = part;
                            }
                            if (name == "Torso") plr.upperTorso = part;
                            if (name == "LowerTorso") plr.lowerTorso = part;
                            if (name == "LeftLowerArm") plr.leftLowerArm = part;
                            if (name == "LeftUpperArm") plr.leftUpperArm = part;
                            if (name == "LeftHand") plr.leftHand = part;
                            if (name == "LeftLowerLeg") plr.leftLowerLeg = part;
                            if (name == "LeftUpperLeg") plr.leftUpperLeg = part;
                            if (name == "LeftFoot") plr.leftFoot = part;
                            if (name == "RightLowerArm") plr.rightLowerArm = part;
                            if (name == "RightUpperArm") plr.rightUpperArm = part;
                            if (name == "RightHand") plr.rightHand = part;
                            if (name == "RightLowerLeg") plr.rightLowerLeg = part;
                            if (name == "RightUpperLeg") plr.rightUpperLeg = part;
                            if (name == "RightFoot") plr.rightFoot = part;
                            if (name == "HumanoidRootPart") plr.rootPart = part;
                        }

                        g_tempPlayers.push_back(std::move(plr));
                        g_knownAddresses.insert(plr.address);
                    }

                    std::lock_guard<std::mutex> lock(cachedPlayersMutex);
                    syncList(storage::player_cache, g_tempPlayers);
                }
                else if (storage::gameid == 3021395192) { //  Riotfall
                    auto players = getRiotfallPlayers();

                    for (auto& player : players) {
                        Engine::PlayerIns plr{};
                        plr.address = player.address;

                        Engine::Instance localPlayerCheck = Engine::Instance(mem::read<uintptr_t>(storage::players.address + Offsets::Player::LocalPlayer));
                        if (localPlayerCheck.address) {
                            storage::localplayer.name = localPlayerCheck.GetName();
                        }

                        std::string name = player.GetName();
                        if (name == storage::localplayer.name) continue;

                        plr.name = name;

                        for (auto& part : player.GetChildren()) {
                            std::string name = part.GetName();

                            if (name == "Top") {
                                plr.head = part;
                            }
                            if (name == "Center") plr.rootPart = part;
                            //if (name == "Center") plr.upperTorso = part;
                            if (name == "Bottom") plr.rightLeg = part;
                            if (name == "Bottom") plr.leftLeg = part;
                        }

                        g_tempPlayers.push_back(std::move(plr));
                        g_knownAddresses.insert(plr.address);
                    }

                    std::lock_guard<std::mutex> lock(cachedPlayersMutex);
                    syncList(storage::player_cache, g_tempPlayers);
                }
                else if (storage::gameid == 4712109542) {
                    auto players = getLoneSurvivalPlayers();

                    for (auto& player : players) {
                        Engine::PlayerIns plr{};
                        plr.address = player.address;

                        Engine::Instance localPlayerCheck = Engine::Instance(mem::read<uintptr_t>(storage::players.address + Offsets::Player::LocalPlayer));
                        if (localPlayerCheck.address) {
                            storage::localplayer.name = localPlayerCheck.GetName();
                        }

                        std::string name = player.GetName();
                        if (name == storage::localplayer.name) continue;

                        plr.name = name;

                        for (auto& part : player.GetChildren()) {
                            std::string name = part.GetName();

                            if (name == "Head") {
                                plr.head = part;
                            }
                            if (name == "Torso") plr.upperTorso = part;
                            if (name == "LowerTorso") plr.lowerTorso = part;
                            if (name == "LeftLowerArm") plr.leftLowerArm = part;
                            if (name == "LeftUpperArm") plr.leftUpperArm = part;
                            if (name == "LeftHand") plr.leftHand = part;
                            if (name == "LeftLowerLeg") plr.leftLowerLeg = part;
                            if (name == "LeftUpperLeg") plr.leftUpperLeg = part;
                            if (name == "LeftFoot") plr.leftFoot = part;
                            if (name == "RightLowerArm") plr.rightLowerArm = part;
                            if (name == "RightUpperArm") plr.rightUpperArm = part;
                            if (name == "RightHand") plr.rightHand = part;
                            if (name == "RightLowerLeg") plr.rightLowerLeg = part;
                            if (name == "RightUpperLeg") plr.rightUpperLeg = part;
                            if (name == "RightFoot") plr.rightFoot = part;
                            if (name == "HumanoidRootPart") plr.rootPart = part;
                        }

                        g_tempPlayers.push_back(std::move(plr));
                        g_knownAddresses.insert(plr.address);
                    }

                    std::lock_guard<std::mutex> lock(cachedPlayersMutex);
                    syncList(storage::player_cache, g_tempPlayers);
                }
                else if (storage::gameid == 113491250) {
                    std::unordered_map<std::string, Engine::Instance> playerserviceTeams;
                    
                    if (storage::players.address) {
                        auto playerserviceChildren = storage::players.GetChildren();
                        for (auto& player : playerserviceChildren) {
                            if (!player.address) continue;
                            if (player.GetClass() != "Player") continue;
                            
                            std::string playerName = player.GetName();
                            Engine::Instance team = mem::read<Engine::Instance>(player.address + Offsets::Player::Team);
                            playerserviceTeams[playerName] = team;
                        }
                    }
                    
                    Engine::Instance TeamsFolder = storage::workspace.FindFirstChild("Players");

                    if (TeamsFolder.address && TeamsFolder.GetChildren().size() == 2) {
                        auto teams = TeamsFolder.GetChildren();
                        
                        Engine::Instance localPlayerTeam;
                        auto localPlayer = storage::players.GetLocalPlayer();
                        if (localPlayer.address) {
                            localPlayerTeam = mem::read<Engine::Instance>(localPlayer.address + Offsets::Player::Team);
                        }

                        for (auto& team : teams) {
                            for (Engine::Instance PlayerModel : team.GetChildren()) {
                                Engine::PlayerIns plr;
                                plr.address = PlayerModel.address;

                                for (auto part : PlayerModel.GetChildren()) {
                                    auto mesh = part.FindFirstChildOfClass("SpecialMesh");
                                    if (!mesh.address) continue;

								Engine::Instance billboard = part.FindFirstChildOfClass("BillboardGui");

								if (billboard.address != 0) {
									Engine::Instance textLabel = billboard.FindFirstChildOfClass("TextLabel");
									if (textLabel.address != 0) {
										plr.name = mem::fetchstring(textLabel.address + 0xe40);
									}
                                    
                                    auto it = playerserviceTeams.find(plr.name);
                                    if (it != playerserviceTeams.end()) {
                                        plr.team = it->second;
                                    }

                                    plr.head = part;
                                    plr.headSize = { 1.f, 1.f, 1.f };
                                    continue;
								}

									if (part.FindFirstChildOfClass("SpotLight").address != 0)
									{
                                        plr.upperTorso = part;
                                        plr.upperTorsoSize = { 2.f, 2.f, 1.f };
										continue;
									}

                                    if (!plr.pfLimbs1.address)
                                        plr.pfLimbs1 = part;
                                    else if (!plr.pfLimbs2.address)
                                        plr.pfLimbs2 = part;
                                    else if (!plr.pfLimbs3.address)
                                        plr.pfLimbs3 = part;
                                    else if (!plr.pfLimbs4.address)
                                        plr.pfLimbs4 = part;
                                    else if (!plr.pfLimbs5.address)
                                        plr.pfLimbs5 = part;
                                }
                                
                                if (localPlayerTeam.address && plr.team.address) {
                                    if (plr.team.address == localPlayerTeam.address) {
                                        continue;
                                    }
                                }

                                g_tempPlayers.push_back(std::move(plr));
                                g_knownAddresses.insert(plr.address);
                            }
                        }
                    }
                }
                else if (storage::gameid == 5995470825) {
                    // Variables pour comptage
                    int totalPlayersFound = 0;
                    int validCharacters = 0;
                    int addedToCache = 0;

                    try {
                        // Vérifier que players service est valide
                        if (!storage::players.address) {
                            return;
                        }

                        auto localPlayerInst = storage::players.GetLocalPlayer();
                        auto children = storage::players.GetChildren();

                        for (Engine::Instance& player : children) {
                            if (!player.address) {
                                continue;
                            }

                            std::string className = player.GetClass();
                            if (className != "Player") {
                                continue;
                            }

                            totalPlayersFound++;
                            std::string playerName = player.GetName();

                            // Skip local player only if localplayercheck is false AND Allow Local Player is disabled
                            if (!storage::localplayercheck && !storage::visuals::allow_local_player && player.address == localPlayerInst.address) {
                                continue;
                            }

                            // MÉTHODE ALTERNATIVE 1 : Chercher dans le workspace
                            Engine::Instance character;
                            bool foundCharacter = false;

                            // Si tu as accès au workspace, chercher le character par nom
                            if (storage::workspace.address) {
                                auto workspaceChildren = storage::workspace.GetChildren();
                                for (auto& child : workspaceChildren) {
                                    if (!child.address) continue;

                                    std::string childName = child.GetName();
                                    std::string childClass = child.GetClass();

                                    // Le character a généralement le même nom que le joueur
                                    if (childName == playerName && childClass == "Model") {
                                        // Vérifier que c'est bien un character (a un Humanoid)
                                        auto humanoid = child.FindFirstChild("Humanoid");
                                        auto rootPart = child.FindFirstChild("HumanoidRootPart");

                                        if (humanoid.address && rootPart.address) {
                                            character = child;
                                            foundCharacter = true;
                                            break;
                                        }
                                    }
                                }
                            }

                            // MÉTHODE ALTERNATIVE 2 : Si pas de workspace, essayer d'autres méthodes
                            if (!foundCharacter) {
                                // Méthode 2a : Essayer GetCharacter() au lieu de GetModelInstance()
                                try {
                                    // Si cette méthode existe dans ton moteur
                                    // character = player.GetCharacter();
                                    // if (character.address) foundCharacter = true;
                                }
                                catch (...) {}

                                // Méthode 2b : Essayer de lire directement depuis la mémoire
                                // Cette partie dépend de ton implémentation moteur
                            }

                            if (!foundCharacter) {
                                continue;
                            }

                            // Maintenant on a un character, procéder normalement
                            validCharacters++;

                            Engine::PlayerIns entity;
                            entity.name = playerName;
                            entity.address = player.address;
                            entity.character = character;

                            try {
                                entity.displayname = player.GetDisplayName();
                            }
                            catch (...) {
                                entity.displayname = playerName;
                            }

                            try {
                                entity.team = player.GetTeam();
                            }
                            catch (...) {
                                entity.team = Engine::Instance();
                            }

                            // Récupérer les parties
                            entity.rootPart = character.FindFirstChild("HumanoidRootPart");
                            entity.humanoid = character.FindFirstChild("Humanoid");
                            entity.head = character.FindFirstChild("Head");

                            if (!entity.rootPart.address || !entity.humanoid.address) {
                                continue;
                            }

                            // Santé
                            try {
                                entity.health = entity.humanoid.GetHealth();
                                entity.maxhealth = entity.humanoid.GetMaxHealth();
                                entity.r15 = entity.humanoid.GetRigType();
                            }
                            catch (...) {
                                entity.health = 100;
                                entity.maxhealth = 100;
                                entity.r15 = 1;
                            }

                            // Position
                            try {
                                entity.rootpartpos = entity.rootPart.GetPartPos();
                                if (entity.head.address) {
                                    entity.headPos = entity.head.GetPartPos();
                                }
                            }
                            catch (...) {
                                continue;
                            }

                            // Parties du corps (version simplifiée)
                            g_cachedChildren.clear();
                            auto charChildren = character.GetChildren();
                            for (auto& child : charChildren) {
                                if (child.address) {
                                    g_cachedChildren[child.GetName()] = child;
                                }
                            }

                            // R15 vs R6
                            if (g_cachedChildren["LeftUpperLeg"].address) {
                                entity.r15 = 1;
                                entity.upperTorso = g_cachedChildren["UpperTorso"];
                                entity.lowerTorso = g_cachedChildren["LowerTorso"];
                                entity.leftHand = g_cachedChildren["LeftHand"];
                                entity.rightHand = g_cachedChildren["RightHand"];
                                entity.leftLowerArm = g_cachedChildren["LeftLowerArm"];
                                entity.rightLowerArm = g_cachedChildren["RightLowerArm"];
                                entity.leftUpperArm = g_cachedChildren["LeftUpperArm"];
                                entity.rightUpperArm = g_cachedChildren["RightUpperArm"];
                                entity.leftFoot = g_cachedChildren["LeftFoot"];
                                entity.leftLowerLeg = g_cachedChildren["LeftLowerLeg"];
                                entity.leftUpperLeg = g_cachedChildren["LeftUpperLeg"];
                                entity.rightLowerLeg = g_cachedChildren["RightLowerLeg"];
                                entity.rightFoot = g_cachedChildren["RightFoot"];
                                entity.rightUpperLeg = g_cachedChildren["RightUpperLeg"];
                            }
                            else {
                                entity.r15 = 0;
                                entity.upperTorso = g_cachedChildren["Torso"];
                                entity.leftUpperArm = g_cachedChildren["Left Arm"];
                                entity.rightUpperArm = g_cachedChildren["Right Arm"];
                                entity.leftUpperLeg = g_cachedChildren["Left Leg"];
                                entity.rightUpperLeg = g_cachedChildren["Right Leg"];
                            }

                            // Outil
                            auto tool = character.FindFirstChildOfClass("Tool");
                            entity.currentTool = tool;
                            entity.currentToolName = tool.address ? tool.GetName() : "[NONE]";

                            // BodyEffects
                            entity.bodyEffects = character.FindFirstChild("BodyEffects");

                            // Ajouter au cache
                            g_tempPlayers.push_back(std::move(entity));
                            addedToCache++;
                        }

                    }
                    catch (const std::exception& e) {
                        // Exception silencieuse
                    }
                    catch (...) {
                        // Exception silencieuse
                    }
                    }
                else if (storage::gameid == 4283416256) {
                    auto players = getDeadlinePlayers();

                    for (auto& player : players) {
                        Engine::PlayerIns plr{};
                        plr.address = player.address;
                        plr.name = player.GetName();
                       
                        g_cachedChildren.clear();
                        auto charChildren = player.GetChildren();
                        for (auto& child : charChildren) {
                            if (child.address) {
                                g_cachedChildren[child.GetName()] = child;
                            }
                        }

                        for (auto& part : player.GetChildren()) {
                            std::string name = part.GetName();

                            if (name == "Head") {
                                plr.head = part;
                                //plr.name = part.FindFirstChild("Nametag").FindFirstChild("tag");
                            }
                            if (name == "Torso") plr.upperTorso = part;
                            if (name == "LowerTorso") plr.lowerTorso = part;
                            if (name == "LeftLowerArm") plr.leftLowerArm = part;
                            if (name == "LeftUpperArm") plr.leftUpperArm = part;
                            if (name == "LeftHand") plr.leftHand = part;
                            if (name == "LeftLowerLeg") plr.leftLowerLeg = part;
                            if (name == "LeftUpperLeg") plr.leftUpperLeg = part;
                            if (name == "LeftFoot") plr.leftFoot = part;
                            if (name == "RightLowerArm") plr.rightLowerArm = part;
                            if (name == "RightUpperArm") plr.rightUpperArm = part;
                            if (name == "RightHand") plr.rightHand = part;
                            if (name == "RightLowerLeg") plr.rightLowerLeg = part;
                            if (name == "RightUpperLeg") plr.rightUpperLeg = part;
                            if (name == "RightFoot") plr.rightFoot = part;
                            if (name == "HumanoidRootPart") plr.rootPart = part;
                        }

                        g_tempPlayers.push_back(std::move(plr));
                        g_knownAddresses.insert(plr.address);
                    }

                    std::lock_guard<std::mutex> lock(cachedPlayersMutex);
                    syncList(storage::player_cache, g_tempPlayers);
                }
                else if (storage::gameid == 4620241901) {
                    auto players = getTridentSurvivalPlayers();

                    for (auto& player : players) {
                        Engine::PlayerIns plr{};
                        plr.address = player.address;
                        plr.name = player.GetName();

                        for (auto& part : player.GetChildren()) {
                            std::string name = part.GetName();

                            if (name == "Head") {
                                plr.head = part;
                                plr.name = mem::fetchstring(part.FindFirstChild("Nametag").FindFirstChild("tag").address + 0xa98);
                            }
                            if (name == "Torso") plr.upperTorso = part;
                            if (name == "LowerTorso") plr.lowerTorso = part;
                            if (name == "LeftLowerArm") plr.leftLowerArm = part;
                            if (name == "LeftUpperArm") plr.leftUpperArm = part;
                            if (name == "LeftHand") plr.leftHand = part;
                            if (name == "LeftLowerLeg") plr.leftLowerLeg = part;
                            if (name == "LeftUpperLeg") plr.leftUpperLeg = part;
                            if (name == "LeftFoot") plr.leftFoot = part;
                            if (name == "RightLowerArm") plr.rightLowerArm = part;
                            if (name == "RightUpperArm") plr.rightUpperArm = part;
                            if (name == "RightHand") plr.rightHand = part;
                            if (name == "RightLowerLeg") plr.rightLowerLeg = part;
                            if (name == "RightUpperLeg") plr.rightUpperLeg = part;
                            if (name == "RightFoot") plr.rightFoot = part;
                            if (name == "HumanoidRootPart") plr.rootPart = part;
                        }

                        g_tempPlayers.push_back(std::move(plr));
                        g_knownAddresses.insert(plr.address);
                    }

                    std::lock_guard<std::mutex> lock(cachedPlayersMutex);
                    syncList(storage::player_cache, g_tempPlayers);
                }
                else {
                    for (Engine::Instance& player : entityPool.GetChildren()) {
                        if (!player.address) continue;
                        if (player.GetClass() != "Player") continue;

                        auto character = player.GetModelInstance();
                        if (!character.address) continue;

                        g_cachedChildren.clear();
                        for (auto& child : character.GetChildren()) {
                            g_cachedChildren[child.GetName()] = child;
                        }

                        Engine::PlayerIns entity;
                        entity.name = player.GetName();
                        entity.displayname = player.GetDisplayName();
                        entity.address = player.address;
                        entity.character = character;
                        entity.head = g_cachedChildren["Head"];
                        entity.rootPart = g_cachedChildren["HumanoidRootPart"];
                        entity.humanoid = g_cachedChildren["Humanoid"];

                        if (entity.humanoid.address) {
                            entity.r15 = entity.humanoid.GetRigType();
                            entity.health = entity.humanoid.GetHealth();
                            entity.maxhealth = entity.humanoid.GetMaxHealth();
                        }
                        if (g_cachedChildren["LeftUpperLeg"].address) {
                            entity.r15 = 1;
                            entity.upperTorso = g_cachedChildren["UpperTorso"];
                            entity.lowerTorso = g_cachedChildren["LowerTorso"];
                            entity.leftHand = g_cachedChildren["LeftHand"];
                            entity.rightHand = g_cachedChildren["RightHand"];
                            entity.leftLowerArm = g_cachedChildren["LeftLowerArm"];
                            entity.rightLowerArm = g_cachedChildren["RightLowerArm"];
                            entity.leftUpperArm = g_cachedChildren["LeftUpperArm"];
                            entity.rightUpperArm = g_cachedChildren["RightUpperArm"];
                            entity.leftFoot = g_cachedChildren["LeftFoot"];
                            entity.leftLowerLeg = g_cachedChildren["LeftLowerLeg"];
                            entity.leftUpperLeg = g_cachedChildren["LeftUpperLeg"];
                            entity.rightLowerLeg = g_cachedChildren["RightLowerLeg"];
                            entity.rightFoot = g_cachedChildren["RightFoot"];
                            entity.rightUpperLeg = g_cachedChildren["RightUpperLeg"];
                        }
                        else {
                            entity.r15 = 0;
                            entity.upperTorso = g_cachedChildren["Torso"];
                            entity.leftUpperArm = g_cachedChildren["Left Arm"];
                            entity.rightUpperArm = g_cachedChildren["Right Arm"];
                            entity.leftUpperLeg = g_cachedChildren["Left Leg"];
                            entity.rightUpperLeg = g_cachedChildren["Right Leg"];
                        }
                        auto tool = character.FindFirstChildOfClass("Tool");
                        entity.currentTool = tool;
                        entity.currentToolName = tool.address ? tool.GetName() : "[NONE]";

                        entity.bodyEffects = character.FindFirstChild("BodyEffects");
                        entity.team = player.GetTeam();
                        if (entity.head.address) {
                            entity.headPos = entity.head.GetPartPos();
                            entity.headSize = entity.head.GetSize();
                        }
                        if (entity.rootPart.address) {
                            entity.rootpartpos = entity.rootPart.GetPartPos();
                            entity.rootPartSize = entity.rootPart.GetSize();
                        }
                        if (player.address == storage::players.GetLocalPlayer().address) {
                            storage::localplayer = entity;
                            // Only skip adding to cache if localplayercheck is false AND Allow Local Player is disabled
                            if (!storage::localplayercheck && !storage::visuals::allow_local_player) {
                                continue;
                            }
                        }

                        g_tempPlayers.push_back(std::move(entity));
                        std::this_thread::sleep_for(std::chrono::microseconds(5)); 
                    }
                }
                {
                    std::lock_guard<std::mutex> lock(cachedPlayersMutex);
                    syncList(storage::player_cache, g_tempPlayers);
                }

                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
            };
        std::thread updateThread(mainUpdateLoop);
        updateThread.detach();

        while (running) {
            Sleep(100);
        }
    }
}
void CleanupGlobalMemory() {
    if (Engine::g_entityMapCache.size() > Engine::MAX_PLAYERS) {
        Engine::g_entityMapCache.clear();
        Engine::g_entityMapCache.reserve(Engine::MAX_PLAYERS);
    }

    if (Engine::g_knownAddresses.size() > Engine::MAX_KNOWN_ADDRESSES) {
        Engine::g_knownAddresses.clear();
        Engine::g_knownAddresses.reserve(Engine::MAX_KNOWN_ADDRESSES);
    }

    Engine::g_cachedChildren.clear();
    Engine::g_cachedChildren.reserve(Engine::MAX_CACHED_CHILDREN);
}