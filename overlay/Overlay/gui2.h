#pragma once
#include <stack>
#include <unordered_set>
#include <filesystem> 
#include <vector>
#include <string>
#include "../xorstr/xorstr.hpp"
#include <unordered_map>
#include "../../source/Engine/CheatEntry.hpp"
#include "../../source/configs/configs.hpp"
#include "../imgui/imgui.h"
#include "../../source/storage/Globals.hpp"
#include "../gui/settings/functions.h"

inline std::string GetConfigFolderPath()
{
    std::string configFolderPath = Engine::appdata_path() + "/Givenchy/configs";

    if (!std::filesystem::exists(configFolderPath))
    {
        std::filesystem::create_directories(configFolderPath);
    }

    return configFolderPath;
}
inline std::vector<std::string> configFiles;
inline std::string configFolderPath = GetConfigFolderPath();
inline void RenderExplorer() {
    static Engine::Instance selectedPart;
    static std::unordered_set<uint64_t> spectatedParts;
    static std::unordered_map<uint64_t, std::vector<Engine::Instance>> nodeCache;
    static std::unordered_map<uint64_t, bool> nodeExpandedCache;
    static std::unordered_map<uint64_t, std::string> nodeNameCache;
    static std::unordered_map<uint64_t, std::string> nodeClassNameCache;
    static std::unordered_map<uint64_t, std::string> nodeTeamCache;
    static std::unordered_map<uint64_t, std::string> nodeUniqueIdCache;
    static std::unordered_map<uint64_t, std::string> nodeModel;
    static bool isCacheInitialized = false;
    static auto lastCacheRefresh = std::chrono::steady_clock::now();

    static std::unordered_map<uint64_t, std::string> nodePath;

    static std::string searchQuery;

    auto matchesSearchQuery = [&](const Engine::Instance& node) {
        return nodeNameCache[node.address].find(searchQuery) != std::string::npos ||
            nodeClassNameCache[node.address].find(searchQuery) != std::string::npos;
        };

    auto cacheNode = [&](Engine::Instance& node) {
        if (nodeCache.find(node.address) == nodeCache.end()) {
            nodeCache[node.address] = node.GetChildren();
            nodeNameCache[node.address] = node.GetName();
            nodeTeamCache[node.address] = node.GetTeam().GetName();
            nodeClassNameCache[node.address] = node.GetClass();
            nodeModel[node.address] = node.GetModelInstance().GetName();
            nodeUniqueIdCache[node.address] = std::to_string(node.address);

            std::string path = node.GetName();
            Engine::Instance parent = node.GetParent();
            while (parent.address != 0) {
                if (nodeCache.find(parent.address) == nodeCache.end()) {
                    nodeCache[parent.address] = parent.GetChildren();
                    nodeNameCache[parent.address] = parent.GetName();
                }
                std::string parentName = nodeNameCache[parent.address];
                if (!parentName.empty()) {
                    path = parentName + "." + path;
                }
                parent = parent.GetParent();
            }
            nodePath[node.address] = path;
        }
        };

    try {
        auto& datamodel = storage::game;
        Engine::Instance root_instance(datamodel.address);

        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(now - lastCacheRefresh).count() >= 2) {
            nodeCache.clear();
            nodeNameCache.clear();
            nodeClassNameCache.clear();
            nodeUniqueIdCache.clear();
            isCacheInitialized = false;
            lastCacheRefresh = now;
        }

        if (!isCacheInitialized) {
            cacheNode(root_instance);
            isCacheInitialized = true;
        }

        ImGuiStyle& style = ImGui::GetStyle();
        ImGui::PushStyleColor(ImGuiCol_Border, style.Colors[ImGuiCol_SliderGrab]);
        ImGui::PushStyleColor(ImGuiCol_WindowShadow, style.Colors[ImGuiCol_SliderGrab]);

        ImGui::Begin("Explorer", nullptr, ImGuiWindowFlags_NoTitleBar);
        ImGui::PopStyleColor(2);

        static char searchQueryBuffer[256] = "";

        strncpy_s(searchQueryBuffer, searchQuery.c_str(), sizeof(searchQueryBuffer) - 1);
        searchQueryBuffer[sizeof(searchQueryBuffer) - 1] = '\0';


        if (ImGui::InputText("Search", searchQueryBuffer, sizeof(searchQueryBuffer))) {
            searchQuery = std::string(searchQueryBuffer);
        }



        ImGui::BeginChild("Explorer", ImVec2(0, ImGui::GetContentRegionAvail().y - 205));

        for (auto& child : nodeCache[root_instance.address]) {
            if (!matchesSearchQuery(child)) {
                continue;
            }

            std::stack<std::pair<Engine::Instance, int>> stack;
            stack.push({ child, 0 });

            while (!stack.empty()) {
                auto [node, indentLevel] = stack.top();
                stack.pop();

                cacheNode(node);

                ImGui::SetCursorPosX(20.0f * indentLevel);
                ImGui::PushID(nodeUniqueIdCache[node.address].c_str());

                const std::vector<Engine::Instance>& children = nodeCache[node.address];
                bool hasChildren = !children.empty();

                std::string displayText;
                if (nodeClassNameCache[node.address] == "Workspace") {
                }
                else if (nodeClassNameCache[node.address] == "Players") {
                }
                else if (nodeClassNameCache[node.address] == "Folder") {
                }
                else if (nodeClassNameCache[node.address] == "Part" ||
                    nodeClassNameCache[node.address] == "BasePart") {
                }
                else if (nodeClassNameCache[node.address].find("Script") != std::string::npos) {
                }
                else {
                    displayText = "";
                }

                displayText += " " + nodeNameCache[node.address] + " [" + nodeClassNameCache[node.address] + "]";

                bool isExpanded = ImGui::TreeNodeEx(displayText.c_str(),
                    hasChildren ? 0 : ImGuiTreeNodeFlags_Leaf);

                if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
                    selectedPart = node;
                }

                if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) {
                    ImGui::OpenPopup("NodeContextMenu");
                }

                if (ImGui::BeginPopup("NodeContextMenu")) {
                    if (ImGui::MenuItem("Copy Hex Address")) {
                        ImGui::SetClipboardText(nodeUniqueIdCache[node.address].c_str());
                    }

                    if (ImGui::MenuItem("Teleport To Part")) {
                        Engine::Vector3 partPosition = node.GetPartPos();
                        const float verticalOffset = 5.0f;
                        partPosition.y += verticalOffset;
                        storage::players.GetLocalPlayer().GetModelInstance().FindFirstChild("HumanoidRootPart").SetPartPos(partPosition);
                    }

                    ImGui::EndPopup();
                }

                if (isExpanded) {
                    for (auto it = children.rbegin(); it != children.rend(); ++it) {
                        stack.push({ *it, indentLevel + 1 });
                    }
                    ImGui::TreePop();
                }

                ImGui::PopID();
            }
        }

        ImGui::EndChild();


        ImGui::TextColored(ImVec4(0.7f, 0.7f, 0.7f, 1.0f), "Properties");
        ImGui::Separator();

        if (selectedPart.address != 0) {
            if (ImGui::TreeNodeEx("Basic Information", ImGuiTreeNodeFlags_DefaultOpen)) {
                const std::string& nodeName = nodeNameCache[selectedPart.address];
                const std::string& className = nodeClassNameCache[selectedPart.address];
                const std::string& model = nodeModel[selectedPart.address];
                Engine::Instance parent = selectedPart.GetParent();
                std::string parentName = nodeNameCache[parent.address];

                ImGui::Text("Path:"); ImGui::SameLine(120);
                ImGui::TextWrapped("%s", nodePath[selectedPart.address].c_str());

                ImGui::Text("Name:"); ImGui::SameLine(120);
                ImGui::Text("%s", nodeName.c_str());

                ImGui::Text("Class:"); ImGui::SameLine(120);
                ImGui::Text("%s", className.c_str());

                ImGui::Text("Parent:"); ImGui::SameLine(120);
                ImGui::Text("%s", parentName.c_str());

                ImGui::Text("Model:"); ImGui::SameLine(120);
                ImGui::Text("%s", model.c_str());

                ImGui::TreePop();
            }

            if (ImGui::TreeNodeEx("Appearance", ImGuiTreeNodeFlags_DefaultOpen)) {
                int color = selectedPart.GetColor3();
                ImGui::Text("Color:"); ImGui::SameLine(120);
                ImGui::Text("0x%X", color);

                ImGui::TreePop();
            }

            if (ImGui::TreeNodeEx("Instance Value", ImGuiTreeNodeFlags_DefaultOpen)) {
                const std::string& className = nodeClassNameCache[selectedPart.address];

                if (className == "BoolValue") {
                    bool boolValue = selectedPart.getBoolFromValue();
                    ImGui::Text("%s", boolValue ? "true" : "false");
                }
                else if (className == "IntValue") {
                    int intValue = selectedPart.getIntFromValue();
                    ImGui::Text("%d", intValue);
                }
                else if (className == "StringValue") {
                }
                else if (className == "NumberValue") {
                }
                else {
                    ImGui::Text("No specific value");
                }

                ImGui::TreePop();
            }

            if (ImGui::TreeNodeEx("Network", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Text("Address:"); ImGui::SameLine(120);
                ImGui::Text("0x%llX", selectedPart.address);

                ImGui::TreePop();
            }
        }

        ImGui::EndChild();

        ImGui::PopStyleColor(4);
        ImGui::EndChild();
    }
    catch (...) {
    }
}

inline void LoadConfigFiles(std::vector<std::string>& configsList)
{
    configsList.clear();

    std::string configDir = Engine::appdata_path() + "/Givenchy/configs";

    for (const auto& entry : std::filesystem::directory_iterator(configDir))
    {
        if (!entry.is_regular_file())
            continue;

        if (entry.path().extension() == ".cfg")
        {
            configsList.push_back(entry.path().stem().string());
        }
    }
}
inline char configname[100];
inline void ShowConfigWindow()
{
    if (ImGui::BeginChild("Configs", ImVec2(300, 200), true))
    {
        static int selectedConfigIndex = -1;
        static std::vector<std::string> configsList;

        if (configsList.empty())
            LoadConfigFiles(configsList);

        if (!configsList.empty())
        {
            ImGui::SetNextItemWidth(200.0f);

            if (ImGui::Combo("Select Config", &selectedConfigIndex,
                [](void* data, int idx, const char** out_text) {
                    auto& items = *static_cast<std::vector<std::string>*>(data);
                    if (idx < 0 || idx >= (int)items.size())
                        return false;
                    *out_text = items[idx].c_str();
                    return true;
                }, &configsList, (int)configsList.size()))
            {
                strncpy(configname, configsList[selectedConfigIndex].c_str(), IM_ARRAYSIZE(configname));
                configname[IM_ARRAYSIZE(configname) - 1] = '\0';
            }
        }

        ImGui::InputText("Config Name", configname, IM_ARRAYSIZE(configname));

        ImGui::Text("Current config name: %s", configname);

        if (ImGui::Button("Load"))
        {
            if (configname[0] != '\0')
            {
                Engine::configs::load(configname);
                ImGui::Text("Loaded config: %s", configname);
            }
            else
            {
                ImGui::TextColored(ImVec4(1, 0, 0, 1), "Please select or enter a config name.");
            }
        }

        ImGui::SameLine();

        if (ImGui::Button("Save"))
        {
            if (configname[0] != '\0')
            {
                Engine::configs::save(configname);
                LoadConfigFiles(configsList);
            }
        }

        ImGui::SameLine();

        if (ImGui::Button("Refresh"))
        {
            LoadConfigFiles(configsList);
        }

        ImGui::EndChild();
    }
}
inline char search_buffer[64] = {};
inline std::string selectedPlayer;
inline std::vector<std::string> status_options = { "Enemy", "Friendly", "Neutral" };
inline void widget_player_list() {
    ImGui::TextColored(ImVec4(1.f, 0.84f, 0.f, 1.f), "Players Number: %d", (int)storage::player_cache.size());
    ImGui::InputTextWithHint("##search", "Search player...", search_buffer, IM_ARRAYSIZE(search_buffer));
    ImGui::Checkbox("Skip Friendly ESP", &globals::skipFriendlyESP);

    ImGui::Separator();

    std::string search_lower = search_buffer;
    std::transform(search_lower.begin(), search_lower.end(), search_lower.begin(), ::tolower);

    for (const auto& player : storage::player_cache) {
        std::string name_lower = player.name;
        std::transform(name_lower.begin(), name_lower.end(), name_lower.begin(), ::tolower);

        if (!search_lower.empty() && name_lower.find(search_lower) == std::string::npos)
            continue;

        bool selected = (selectedPlayer == player.name);
        if (ImGui::Selectable(player.name.c_str(), selected))
            selectedPlayer = player.name;

        ImGui::SameLine(ImGui::GetWindowWidth() - 100);

        int status = globals::GetPlayerStatus(player.name);
        ImGui::TextColored(
            status == 0 ? ImVec4(1.f, 0.3f, 0.3f, 1.f) :
            status == 1 ? ImVec4(0.3f, 1.f, 0.3f, 1.f) :
            ImVec4(1.f, 1.f, 0.7f, 1.f),
            "%s", status_options[status].c_str());
    }
}
inline bool isSpectating = false;
inline void widget_player_actions() {
    if (selectedPlayer.empty()) {
        ImGui::TextColored(ImVec4(1.f, 0.5f, 0.3f, 1.f), "No player selected.");
        ImGui::Text("Click a player in the list to see actions.");
        return;
    }

    auto target = storage::players.FindFirstChild(selectedPlayer);
    if (!target.address) {
        ImGui::TextColored(ImVec4(1.f, 0, 0, 1.f), "Selected player not found.");
        return;
    }

    ImGui::Text("Selected Player: %s", selectedPlayer.c_str());
    ImGui::Separator();

    if (ImGui::Button("Teleport to Player")) {
        auto hrp = target.GetModelInstance().FindFirstChild("HumanoidRootPart");
        if (hrp.address) {
            auto localChar = storage::players.GetLocalPlayer().GetModelInstance();
            auto localHRP = localChar.FindFirstChild("HumanoidRootPart");
            if (localHRP.address) {
                localHRP.SetPartPos(hrp.GetPartPos() + Engine::Vector3{ 0, 3.5f, 0 });
            }
        }
    }

    ImGui::SameLine();

    if (!isSpectating) {
        if (ImGui::Button("Spectate")) {
            auto head = target.GetModelInstance().FindFirstChild("Head");
            if (head.address) {
                Engine::Instance Camera;
                Camera.SpectatePart(head.address);
                isSpectating = true;
            }
        }
    }
    else {
        if (ImGui::Button("Unspectate")) {
            auto localHead = storage::players.GetLocalPlayer().GetModelInstance().FindFirstChild("Head");
            if (localHead.address) {
                Engine::Instance Camera;
                Camera.SpectatePart(localHead.address);
                isSpectating = false;
            }
        }
    }

    ImGui::Separator();
    ImGui::Text("Player Status:");

    int status = globals::GetPlayerStatus(selectedPlayer);
    if (ImGui::BeginCombo("##status_combo", status_options[status].c_str())) {
        for (int i = 0; i < (int)status_options.size(); i++) {
            bool is_selected = (status == i);
            if (ImGui::Selectable(status_options[i].c_str(), is_selected)) {
                globals::SetPlayerStatus(selectedPlayer, i);
            }
            if (is_selected)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
}
inline static int keystatus1 = 0;
inline static bool Items_ArrayGetter(void* data, int idx, const char** out_text)
{
    const char* const* items = (const char* const*)data;
    if (out_text)
        *out_text = items[idx];
    return true;
}
inline void ChangeKey1(void*) {
    keystatus1 = 1;

    while (true) {
        for (int i = 1; i < 256; ++i) {
            if (GetAsyncKeyState(i) & 0x8000) {
                storage::aimbotkeybind.key = i;
                keystatus1 = 0;
                return;
            }
        }
        Sleep(1);
    }
}
static const char* keyNames1[] =
{

    "Keybind",
    "Left Mouse",
    "Right Mouse",
    "Cancel",
    "Middle Mouse",
    "Mouse 5",
    "Mouse 4",
    "",
    "Backspace",
    "Tab",
    "",
    "",
    "Clear",
    "Enter",
    "",
    "",
    "Shift",
    "Control",
    "Alt",
    "Pause",
    "Caps",
    "",
    "",
    "",
    "",
    "",
    "",
    "Escape",
    "",
    "",
    "",
    "",
    "Space",
    "Page Up",
    "Page Down",
    "End",
    "Home",
    "Left",
    "Up",
    "Right",
    "Down",
    "",
    "",
    "",
    "Print",
    "Insert",
    "Delete",
    "",
    "0",
    "1",
    "2",
    "3",
    "4",
    "5",
    "6",
    "7",
    "8",
    "9",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "A",
    "B",
    "C",
    "D",
    "E",
    "F",
    "G",
    "H",
    "I",
    "J",
    "K",
    "L",
    "M",
    "N",
    "O",
    "P",
    "Q",
    "R",
    "S",
    "T",
    "U",
    "V",
    "W",
    "X",
    "Y",
    "Z",
    "",
    "",
    "",
    "",
    "",
    "Numpad 0",
    "Numpad 1",
    "Numpad 2",
    "Numpad 3",
    "Numpad 4",
    "Numpad 5",
    "Numpad 6",
    "Numpad 7",
    "Numpad 8",
    "Numpad 9",
    "Multiply",
    "Add",
    "",
    "Subtract",
    "Decimal",
    "Divide",
    "F1",
    "F2",
    "F3",
    "F4",
    "F5",
    "F6",
    "F7",
    "F8",
    "F9",
    "F10",
    "F11",
    "F12",
};
inline void HotkeyButton1(int aimkey1, void* changekey1, int status)
{
    const char* preview_value = NULL;
    if (aimkey1 >= 0 && aimkey1 < IM_ARRAYSIZE(keyNames1))
        Items_ArrayGetter(keyNames1, aimkey1, &preview_value);

    std::string aimkeys;
    if (preview_value == NULL)
        aimkeys = ("Aimbot key (press)");
    else
        aimkeys = preview_value;

    if (status == 1)
    {
        aimkeys = ("Press the Key");
    }
    if (status == 1) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.2f, 0.2f, 0.2f, 1.0f));
    }
    else {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
    }

    if (widgets->button(aimkeys.c_str()))
    {
        if (status == 0)
        {
            CreateThread(0, 0, (LPTHREAD_START_ROUTINE)changekey1, nullptr, 0, nullptr);
        }
    }

    ImGui::PopStyleColor(2);
}











inline static int keystatus2 = 0;
inline static bool Items_ArrayGetter2(void* data, int idx, const char** out_text)
{
    const char* const* items = (const char* const*)data;
    if (out_text)
        *out_text = items[idx];
    return true;
}
inline void ChangeKey2(void*) {
    keystatus2 = 1;
    while (true) {
        for (int i = 1; i < 256; ++i) {
            if (GetAsyncKeyState(i) & 0x8000) {
                storage::silentaimkeybind.key = i;
                keystatus2 = 0;
                return;
            }
        }
        Sleep(1);
    }
}
static const char* keyNames2[] =
{
    "Keybind",
    "Left Mouse",
    "Right Mouse",
    "Cancel",
    "Middle Mouse",
    "Mouse 5",
    "Mouse 4",
    "",
    "Backspace",
    "Tab",
    "",
    "",
    "Clear",
    "Enter",
    "",
    "",
    "Shift",
    "Control",
    "Alt",
    "Pause",
    "Caps",
    "",
    "",
    "",
    "",
    "",
    "",
    "Escape",
    "",
    "",
    "",
    "",
    "Space",
    "Page Up",
    "Page Down",
    "End",
    "Home",
    "Left",
    "Up",
    "Right",
    "Down",
    "",
    "",
    "",
    "Print",
    "Insert",
    "Delete",
    "",
    "0",
    "1",
    "2",
    "3",
    "4",
    "5",
    "6",
    "7",
    "8",
    "9",
    "",
    "",
    "",
    "",
    "",
    "",
    "",
    "A",
    "B",
    "C",
    "D",
    "E",
    "F",
    "G",
    "H",
    "I",
    "J",
    "K",
    "L",
    "M",
    "N",
    "O",
    "P",
    "Q",
    "R",
    "S",
    "T",
    "U",
    "V",
    "W",
    "X",
    "Y",
    "Z",
    "",
    "",
    "",
    "",
    "",
    "Numpad 0",
    "Numpad 1",
    "Numpad 2",
    "Numpad 3",
    "Numpad 4",
    "Numpad 5",
    "Numpad 6",
    "Numpad 7",
    "Numpad 8",
    "Numpad 9",
    "Multiply",
    "Add",
    "",
    "Subtract",
    "Decimal",
    "Divide",
    "F1",
    "F2",
    "F3",
    "F4",
    "F5",
    "F6",
    "F7",
    "F8",
    "F9",
    "F10",
    "F11",
    "F12",
};
inline void HotkeyButton2(int aimkey2, void* changekey2, int status)
{
    const char* preview_value = NULL;
    if (aimkey2 >= 0 && aimkey2 < IM_ARRAYSIZE(keyNames2))
        Items_ArrayGetter2(keyNames2, aimkey2, &preview_value);

    std::string aimkeys;
    if (preview_value == NULL)
        aimkeys = ("Silent Aim Key (press)");
    else
        aimkeys = preview_value;

    if (status == 1)
    {
        aimkeys = ("Press the Key");
    }

    if (status == 1) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.2f, 0.2f, 0.2f, 1.0f));
    }
    else {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
    }

    if (widgets->button(aimkeys.c_str()))
    {
        if (status == 0)
        {
            CreateThread(0, 0, (LPTHREAD_START_ROUTINE)changekey2, nullptr, 0, nullptr);
        }
    }

    ImGui::PopStyleColor(2);
}































inline static int keystatusSpeed = 0;
inline void ChangeKeySpeed(void* blank)
{
    keystatusSpeed = 1;

    while (true)
    {
        for (int i = 1; i < 256; ++i)
        {
            if (GetAsyncKeyState(i) & 0x8000)
            {
                storage::speedkeybind.key = i;
                keystatusSpeed = 0;
                return;
            }
        }
        Sleep(1);
    }
}
inline void HotkeyButtonSpeed(int key, void* changekeyfunc, int status)
{
    const char* preview_value = nullptr;
    if (key >= 0 && key < IM_ARRAYSIZE(keyNames1))
        preview_value = keyNames1[key];

    std::string button_text = preview_value ? preview_value : "TriggerBot key (press)";
    if (status == 1)
        button_text = "Press the Key";

    if (status == 1) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.2f, 0.2f, 0.2f, 1));
    }
    else {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.5f, 0.5f, 0.5f, 1));
    }

    if (widgets->button(button_text.c_str()))
    {
        if (status == 0)
        {
            CreateThread(0, 0, (LPTHREAD_START_ROUTINE)changekeyfunc, nullptr, 0, nullptr);
        }
    }

    ImGui::PopStyleColor(2);
}











inline static int keystatusJump = 0;
inline void ChangeKeyJump(void* blank)
{
    keystatusJump = 1;

    while (true)
    {
        for (int i = 1; i < 256; ++i)
        {
            if (GetAsyncKeyState(i) & 0x8000)
            {
                storage::jumppowerkeybind.key = i;
                keystatusJump = 0;
                return;
            }
        }
        Sleep(1);
    }
}
inline void HotkeyButtonJump(int key, void* changekeyfunc, int status)
{
    const char* preview_value = nullptr;
    if (key >= 0 && key < IM_ARRAYSIZE(keyNames1))
        preview_value = keyNames1[key];

    std::string button_text = preview_value ? preview_value : "TriggerBot key (press)";
    if (status == 1)
        button_text = "Press the Key";

    if (status == 1) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.2f, 0.2f, 0.2f, 1));
    }
    else {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.5f, 0.5f, 0.5f, 1));
    }

    if (widgets->button(button_text.c_str()))
    {
        if (status == 0)
        {
            CreateThread(0, 0, (LPTHREAD_START_ROUTINE)changekeyfunc, nullptr, 0, nullptr);
        }
    }

    ImGui::PopStyleColor(2);
}











inline void HotkeyButtonFly(int key, void* changekeyfunc, int status)
{
    const char* preview_value = nullptr;
    if (key >= 0 && key < IM_ARRAYSIZE(keyNames1))
        preview_value = keyNames1[key];

    std::string button_text = preview_value ? preview_value : "TriggerBot key (press)";
    if (status == 1)
        button_text = "Press the Key";

    if (status == 1) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.2f, 0.2f, 0.2f, 1));
    }
    else {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.5f, 0.5f, 0.5f, 1));
    }

    if (widgets->button(button_text.c_str()))
    {
        if (status == 0)
        {
            CreateThread(0, 0, (LPTHREAD_START_ROUTINE)changekeyfunc, nullptr, 0, nullptr);
        }
    }

    ImGui::PopStyleColor(2);
}

inline static int keystatusNoclip = 0;
inline void ChangeKeyNoclip(void* blank)
{
    keystatusNoclip = 1;

    while (true)
    {
        for (int i = 1; i < 256; ++i)
        {
            if (GetAsyncKeyState(i) & 0x8000)
            {
                storage::noclipkeybind.key = i;
                keystatusNoclip = 0;
                return;
            }
        }
        Sleep(1);
    }
}
inline void HotkeyButtonNoclip(int key, void* changekeyfunc, int status)
{
    const char* preview_value = nullptr;
    if (key >= 0 && key < IM_ARRAYSIZE(keyNames1))
        preview_value = keyNames1[key];

    std::string button_text = preview_value ? preview_value : "Noclip key (press)";
    if (status == 1)
        button_text = "Press the Key";

    if (status == 1) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.2f, 0.2f, 0.2f, 1));
    }
    else {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.5f, 0.5f, 0.5f, 1));
    }

    if (widgets->button(button_text.c_str()))
    {
        if (status == 0)
        {
            CreateThread(0, 0, (LPTHREAD_START_ROUTINE)changekeyfunc, nullptr, 0, nullptr);
        }
    }

    ImGui::PopStyleColor(2);
}










