#include "configs.hpp"

#include <iostream>
#include <fstream>
#include <ShlObj.h>
#include <filesystem>
#include "../storage/Globals.hpp"
#include "../../keyauth/json.hpp"

using namespace nlohmann;
void replace(std::string& str, const std::string& from, const std::string& to) {
    std::size_t start_position = str.find(from);
    if (start_position == std::string::npos) return;
    str.replace(start_position, from.length(), to);
}
void save_file(const std::string& path, const std::string& data) {
    // Ensure the directory exists
    std::filesystem::path filePath(path);
    std::filesystem::path dirPath = filePath.parent_path();
    
    if (!dirPath.empty() && !std::filesystem::exists(dirPath)) {
        try {
            std::filesystem::create_directories(dirPath);
        }
        catch (const std::exception& e) {
            std::cout << "Failed to create directory: " << dirPath.string() << " - " << e.what() << std::endl;
            return;
        }
    }
    
    std::ofstream out_file(path);
    if (out_file.is_open()) {
        out_file << data;
        out_file.close();
    }
    else {
        std::cout << "Failed to open file for saving: " << path << std::endl;
    }
}
void load_file(const std::string& path, std::string& data) {
    std::ifstream in_file(path);
    if (in_file.is_open()) {
        std::string line;
        data.clear();
        while (std::getline(in_file, line)) {
            data += line;
        }
        in_file.close();
    }
    else {
        std::cout << "Failed to open file for loading: " << path << std::endl;
    }
}
template<typename T>
void load_cfg_option(T& globalsetting, const json& cfg_obj, const std::string& cfg_setting) {
    if (!cfg_obj.contains(cfg_setting)) return;
    globalsetting = cfg_obj[cfg_setting];
}

#define SAVE_KEYBIND(var) config[#var] = storage::var.key
#define LOAD_KEYBIND(var) if (config.contains(#var)) storage::var.key = config[#var]
void Engine::configs::save(const char* name) {
    json config;

#define SAVE_GLOBAL(var) config[#var] = storage::var;

#define SAVE_GLOBAL_NS(ns, var) config[#var] = ns::var;

    config["aimbotkeybind"] = storage::aimbotkeybind.key;
    config["speedkeybind"] = storage::speedkeybind.key;
    config["jumppowerkeybind"] = storage::jumppowerkeybind.key;
    config["flightkeybind"] = storage::flightkeybind.key;
    config["silentaimkeybind"] = storage::silentaimkeybind.key;
    config["menukeybind"] = storage::menukeybind.key;
    config["noclipkeybind"] = storage::noclipkeybind.key;
    config["noclip_mode"] = storage::noclip_mode;


        SAVE_GLOBAL_NS(globals, radar_enabled)
        SAVE_GLOBAL_NS(globals, radar_pos_x)
        SAVE_GLOBAL_NS(globals, radar_pos_y)
        SAVE_GLOBAL_NS(globals, radar_show_distance)
        SAVE_GLOBAL_NS(globals, radar_size)
        SAVE_GLOBAL_NS(globals, smoothcameraX)
        SAVE_GLOBAL_NS(globals, smoothcameraY)
        SAVE_GLOBAL_NS(globals, smoothingx)
        SAVE_GLOBAL_NS(globals, smoothing)
        SAVE_GLOBAL_NS(globals, smoothingy)
        SAVE_GLOBAL_NS(globals, smoothenable)
        SAVE_GLOBAL_NS(globals, TypeTextName)
        SAVE_GLOBAL_NS(globals, TypeTextDistance)
        SAVE_GLOBAL_NS(globals, TypeTextTool)
        SAVE_GLOBAL_NS(globals, TypeHealthBar)
        SAVE_GLOBAL_NS(globals, skipFriendlyESP)
        SAVE_GLOBAL_NS(globals, shakeX)
        SAVE_GLOBAL_NS(globals, shakeY)
        SAVE_GLOBAL_NS(globals, beizer)
        SAVE_GLOBAL_NS(globals, blatant)
        SAVE_GLOBAL_NS(globals, flickbot)
        SAVE_GLOBAL_NS(globals, shake)
        SAVE_GLOBAL_NS(globals, aimbotSensitivity)
        SAVE_GLOBAL_NS(globals, performance_mode)

    {
        json arr = json::array();
        for (int i = 0; i < 3; ++i)
            arr.push_back(globals::HealtBarColor[i]);
        config["HealtBarColor"] = arr;
    }

    {
        json map_json = json::object();
        for (auto& [key, val] : globals::playerStatuses) {
            map_json[key] = val;
        }
        config["playerStatuses"] = map_json;

        json whitelist_json = json::array();
        for (auto& v : globals::whitelist) {
            whitelist_json.push_back(v);
        }
        config["whitelist"] = whitelist_json;

        json blacklist_json = json::array();
        for (auto& v : globals::blacklist) {
            blacklist_json.push_back(v);
        }
        config["blacklist"] = blacklist_json;
    }


    SAVE_GLOBAL(HealthBasedColor)
        SAVE_GLOBAL(health_bar_text)
        SAVE_GLOBAL(cframe)
        SAVE_GLOBAL(localplayercheck)
        SAVE_GLOBAL(knockhecksilent)
        SAVE_GLOBAL(name_esp)
        SAVE_GLOBAL(tool_esp)
        SAVE_GLOBAL(weapon_icon_esp)
        SAVE_GLOBAL(free_aim_sticky)
        SAVE_GLOBAL(silentaim_spoof)
        SAVE_GLOBAL(silentaim_closestpart)
        SAVE_GLOBAL(free_aim_is_in_fov)
        SAVE_GLOBAL(free_aim_fov)
        SAVE_GLOBAL(free_aim_fov_rotation_speed)
        SAVE_GLOBAL(silent_grabbedcheck)
        SAVE_GLOBAL(silent_teamcheck)
        SAVE_GLOBAL(free_aim)
        SAVE_GLOBAL(knifecheck)
        SAVE_GLOBAL(aimbot_teamcheck)
        SAVE_GLOBAL(healthcheck)
        SAVE_GLOBAL(sticky)
        SAVE_GLOBAL(visuals::health_bar)
        SAVE_GLOBAL(free_aim_Draw_fov)
        SAVE_GLOBAL(aimbot)
        SAVE_GLOBAL(offscreen_Check)
        SAVE_GLOBAL(knockcheck)
        SAVE_GLOBAL(enable_health_glow)
        SAVE_GLOBAL(prediction)
        SAVE_GLOBAL(disable_outside_fov)
        SAVE_GLOBAL(fill_box)
        SAVE_GLOBAL(draw_fov)
        SAVE_GLOBAL(visuals::head_dot)
        SAVE_GLOBAL(visuals::box)
        SAVE_GLOBAL(visuals::tracers)
        SAVE_GLOBAL(visuals::tracers_style)
        SAVE_GLOBAL(visuals::name)
        SAVE_GLOBAL(visuals::name_display_mode)
        SAVE_GLOBAL(visuals::distance)
        SAVE_GLOBAL(visuals::teamcheck)
        SAVE_GLOBAL(visuals::chams)
        SAVE_GLOBAL(visuals::fog)
        SAVE_GLOBAL(visuals::crosshair_enabled)
        SAVE_GLOBAL(visuals::sonar_waves)
        SAVE_GLOBAL(visuals::sonar)
        SAVE_GLOBAL(visuals::china_rotation)
        SAVE_GLOBAL(visuals::china_rainbow)
        SAVE_GLOBAL(walkspeed)
        SAVE_GLOBAL(speedtype)
        SAVE_GLOBAL(followsomene)
        SAVE_GLOBAL(nojumpcooldown)
        SAVE_GLOBAL(aimbot_fov_check)
        SAVE_GLOBAL(camera_prediction)
        SAVE_GLOBAL(resolver)
        SAVE_GLOBAL(shake)
        SAVE_GLOBAL(closest_part)
        SAVE_GLOBAL(aimbot_knockcheck)
        SAVE_GLOBAL(hsuis)
        SAVE_GLOBAL(box_type)
        SAVE_GLOBAL(custom_models_enabled)
        SAVE_GLOBAL(walkspeed_mode)
        SAVE_GLOBAL(jumppower_mode)
        SAVE_GLOBAL(hitbox_expander::enabled)
        SAVE_GLOBAL(hitbox_expander::custom_models)
        SAVE_GLOBAL(hitbox_expander::cancollide)
        SAVE_GLOBAL(hitbox_expander::size_x)
        SAVE_GLOBAL(hitbox_expander::size_y)
        SAVE_GLOBAL(hitbox_expander::size_z)
        SAVE_GLOBAL(hitbox_expander::visualize)
        SAVE_GLOBAL(headless)
        SAVE_GLOBAL(glow_size)
        SAVE_GLOBAL(health_y)
        SAVE_GLOBAL(health_x)
        SAVE_GLOBAL(walkspeedvalue)
        SAVE_GLOBAL(jumppower)
        SAVE_GLOBAL(free_aim_fov)
        SAVE_GLOBAL(prediction_x)
        SAVE_GLOBAL(prediction_y)
        SAVE_GLOBAL(sensitivity)
        SAVE_GLOBAL(smoothness_x)
        SAVE_GLOBAL(smoothness_y)
        SAVE_GLOBAL(fov)
        SAVE_GLOBAL(mouse_sensitivity)
        SAVE_GLOBAL(mouse_smoothness)
        SAVE_GLOBAL(smoothness_camera)
        SAVE_GLOBAL(shake_x)
        SAVE_GLOBAL(shake_y)
        SAVE_GLOBAL(walkspeed_speed)
        SAVE_GLOBAL(JumpPower)
        SAVE_GLOBAL(camera_prediction_x)
        SAVE_GLOBAL(camera_prediction_y)
        SAVE_GLOBAL(max_aimbot_distance)
        SAVE_GLOBAL(visuals::fog_start)
        SAVE_GLOBAL(visuals::fog_end)
        SAVE_GLOBAL(visuals::crosshair_size)
        SAVE_GLOBAL(visuals::crosshair_gap)
        SAVE_GLOBAL(visuals::crosshair_gapSpeed)
        SAVE_GLOBAL(visuals::crosshair_thickness)
        SAVE_GLOBAL(visuals::crosshair_baseSpeed)
        SAVE_GLOBAL(visuals::crosshair_fadeDuration)
        SAVE_GLOBAL(free_aim_part)
        SAVE_GLOBAL(aimpart)
        SAVE_GLOBAL(aimbot_mode)
        SAVE_GLOBAL(aimbot_easing_style)
        SAVE_GLOBAL(aimbot_type)
        SAVE_GLOBAL(chamstype)
        SAVE_GLOBAL(visuals::crosshair_styleIdx)
        SAVE_GLOBAL(visuals::crosshair_gapTween)

        config["custom_models_path"] = storage::custom_models_path;
      

        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::color_1[i]);
            config["color_1"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::color_2[i]);
            config["color_2"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::color_5[i]);
            config["color_5"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::box_color[i]);
            config["box_color"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::box_color1[i]);
            config["box_color1"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::distance_color[i]);
            config["distance_color"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::tool_esp_color[i]);
            config["tool_esp_color"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::weapon_icon_color[i]);
            config["weapon_icon_color"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 3; ++i)
                arr.push_back(storage::health_bar_color[i]);
            config["health_bar_color"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 3; ++i)
                arr.push_back(storage::glow_col_dist[i]);
            config["glow_col_dist"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::dot_color[i]);
            config["dot_color"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::chams_color[i]);
            config["chams_color"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::glow_box_color[i]);
            config["glow_box_color"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::fill_box_gradient_color1[i]);
            config["fill_box_gradient_color1"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::fill_box_gradient_color2[i]);
            config["fill_box_gradient_color2"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::tracers_color[i]);
            config["tracers_color"] = arr;
        }

        {
            json arr = json::array();
            for (int i = 0; i < 3; ++i)
                arr.push_back(globals::r3dboxcolor[i]);
            config["r3dboxcolor"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 3; ++i)
                arr.push_back(globals::box_filled_color[i]);
            config["box_filled_color"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(globals::sonar_color[i]);
            config["sonar_color"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(globals::sonar_dot_color[i]);
            config["sonar_dot_color"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 3; ++i)
                arr.push_back(globals::snipline[i]);
            config["snipline"] = arr;
        }
        

        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::visuals::fog_color[i]);
            config["visuals_fog_color"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::visuals::crosshair_color[i]);
            config["visuals_crosshair_color"] = arr;
        }
        {
            json arr = json::array();
            for (int i = 0; i < 4; ++i)
                arr.push_back(storage::hitbox_expander::visualize_color[i]);
            config["hitbox_expander_visualize_color"] = arr;
        }
        SAVE_GLOBAL(streamproof)
        SAVE_GLOBAL(watermark_enabled)




        std::string configPath = appdata_path() + "/Givenchy/configs/" + static_cast<std::string>(name) + ".cfg";
        save_file(configPath, config.dump());
}
void Engine::configs::load(const char* name) {
    std::string cfg_json = "";
    std::string configPath = appdata_path() + "/Givenchy/configs/" + static_cast<std::string>(name) + ".cfg";
    load_file(configPath, cfg_json);

    if (cfg_json.empty()) {
        std::cout << "Config file is empty or invalid: " << name << std::endl;
        return;
    }

    json config = json::parse(cfg_json);

#define LOAD_GLOBAL(var) if (config.contains(#var)) storage::var = config[#var];
#define LOAD_GLOBAL(var) if (config.contains(#var)) storage::var = config[#var];
#define LOAD_GLOBAL_NS(ns, var) if (config.contains(#var)) ns::var = config[#var];


        LOAD_GLOBAL_NS(globals, radar_enabled)
        LOAD_GLOBAL_NS(globals, radar_pos_x)
        LOAD_GLOBAL_NS(globals, radar_pos_y)
        LOAD_GLOBAL_NS(globals, radar_show_distance)
        LOAD_GLOBAL_NS(globals, radar_size)

        if (config.contains("aimbotkeybind")) storage::aimbotkeybind.key = config["aimbotkeybind"];
        if (config.contains("speedkeybind")) storage::speedkeybind.key = config["speedkeybind"];
        if (config.contains("jumppowerkeybind")) storage::jumppowerkeybind.key = config["jumppowerkeybind"];
        if (config.contains("flightkeybind")) storage::flightkeybind.key = config["flightkeybind"];
        if (config.contains("silentaimkeybind")) storage::silentaimkeybind.key = config["silentaimkeybind"];
        if (config.contains("menukeybind")) storage::menukeybind.key = config["menukeybind"];
        if (config.contains("noclipkeybind")) storage::noclipkeybind.key = config["noclipkeybind"];
        if (config.contains("noclip_mode")) storage::noclip_mode = config["noclip_mode"];

        LOAD_GLOBAL_NS(globals, smoothcameraX)
        LOAD_GLOBAL_NS(globals, smoothcameraY)
        LOAD_GLOBAL_NS(globals, smoothingx)
        LOAD_GLOBAL_NS(globals, smoothing)
        LOAD_GLOBAL_NS(globals, smoothingy)
        LOAD_GLOBAL_NS(globals, smoothenable)
        LOAD_GLOBAL_NS(globals, TypeTextName)
        LOAD_GLOBAL_NS(globals, TypeTextDistance)
        LOAD_GLOBAL_NS(globals, TypeTextTool)
        LOAD_GLOBAL_NS(globals, TypeHealthBar)
        LOAD_GLOBAL_NS(globals, skipFriendlyESP)
        LOAD_GLOBAL_NS(globals, shakeX)
        LOAD_GLOBAL_NS(globals, shakeY)
        LOAD_GLOBAL_NS(globals, beizer)
        LOAD_GLOBAL_NS(globals, blatant)
        LOAD_GLOBAL_NS(globals, flickbot)
        LOAD_GLOBAL_NS(globals, shake)
        LOAD_GLOBAL_NS(globals, aimbotSensitivity)
        LOAD_GLOBAL_NS(globals, performance_mode)

        if (config.contains("globals")) {
            auto& n = config["globals"];


            if (n.contains("HealtBarColor") && n["HealtBarColor"].is_array() && n["HealtBarColor"].size() == 3) {
                for (int i = 0; i < 3; ++i)
                    globals::HealtBarColor[i] = n["HealtBarColor"][i].get<float>();
            }
            if (n.contains("playerStatuses") && n["playerStatuses"].is_object()) {
                globals::playerStatuses.clear();
                for (auto& [key, val] : n["playerStatuses"].items()) {
                    globals::playerStatuses[key] = val.get<int>();
                }
            }
            if (n.contains("whitelist") && n["whitelist"].is_array()) {
                globals::whitelist.clear();
                for (auto& v : n["whitelist"]) {
                    globals::whitelist.push_back(v.get<std::string>());
                }
            }

            if (n.contains("blacklist") && n["blacklist"].is_array()) {
                globals::blacklist.clear();
                for (auto& v : n["blacklist"]) {
                    globals::blacklist.push_back(v.get<std::string>());
                }
            }
        }



        LOAD_GLOBAL(box_type)
        LOAD_GLOBAL(HealthBasedColor)
        LOAD_GLOBAL(health_bar_text)
        LOAD_GLOBAL(cframe)
        LOAD_GLOBAL(localplayercheck)
        LOAD_GLOBAL(knockhecksilent)
        LOAD_GLOBAL(name_esp)
        LOAD_GLOBAL(tool_esp)
        LOAD_GLOBAL(weapon_icon_esp)
        LOAD_GLOBAL(free_aim_sticky)
        LOAD_GLOBAL(silentaim_spoof)
        LOAD_GLOBAL(silentaim_closestpart)
        LOAD_GLOBAL(free_aim_is_in_fov)
        LOAD_GLOBAL(free_aim_fov)
        LOAD_GLOBAL(free_aim_fov_rotation_speed)
        LOAD_GLOBAL(silent_grabbedcheck)
        LOAD_GLOBAL(silent_teamcheck)
        LOAD_GLOBAL(free_aim)
        LOAD_GLOBAL(knifecheck)
        LOAD_GLOBAL(aimbot_teamcheck)
        LOAD_GLOBAL(healthcheck)
        LOAD_GLOBAL(sticky)
        LOAD_GLOBAL(visuals::health_bar)
        LOAD_GLOBAL(free_aim_Draw_fov)
        LOAD_GLOBAL(aimbot)
        LOAD_GLOBAL(offscreen_Check)
        LOAD_GLOBAL(knockcheck)
        LOAD_GLOBAL(enable_health_glow)
        LOAD_GLOBAL(prediction)
        LOAD_GLOBAL(disable_outside_fov)
        LOAD_GLOBAL(fill_box)
        LOAD_GLOBAL(draw_fov)
        LOAD_GLOBAL(visuals::head_dot)
        LOAD_GLOBAL(visuals::box)
        LOAD_GLOBAL(visuals::tracers)
        LOAD_GLOBAL(visuals::tracers_style)
        LOAD_GLOBAL(visuals::name)
        LOAD_GLOBAL(visuals::name_display_mode)
        LOAD_GLOBAL(visuals::distance)
        LOAD_GLOBAL(visuals::teamcheck)
        LOAD_GLOBAL(visuals::chams)
        LOAD_GLOBAL(visuals::fog)
        LOAD_GLOBAL(visuals::crosshair_enabled)
        LOAD_GLOBAL(visuals::sonar_waves)
        LOAD_GLOBAL(visuals::sonar)
        LOAD_GLOBAL(visuals::china_rotation)
        LOAD_GLOBAL(visuals::china_rainbow)
        LOAD_GLOBAL(walkspeed)
        LOAD_GLOBAL(speedtype)
        LOAD_GLOBAL(followsomene)
        LOAD_GLOBAL(nojumpcooldown)
        LOAD_GLOBAL(aimbot_fov_check)
        LOAD_GLOBAL(camera_prediction)
        LOAD_GLOBAL(resolver)
        LOAD_GLOBAL(shake)
        LOAD_GLOBAL(closest_part)
        LOAD_GLOBAL(aimbot_knockcheck)
        LOAD_GLOBAL(hsuis)
        LOAD_GLOBAL(glow_size)
        LOAD_GLOBAL(health_y)
        LOAD_GLOBAL(health_x)
        LOAD_GLOBAL(walkspeedvalue)
        LOAD_GLOBAL(jumppower)
        LOAD_GLOBAL(free_aim_fov)
        LOAD_GLOBAL(prediction_x)
        LOAD_GLOBAL(prediction_y)
        LOAD_GLOBAL(sensitivity)
        LOAD_GLOBAL(smoothness_x)
        LOAD_GLOBAL(smoothness_y)
        LOAD_GLOBAL(fov)
        LOAD_GLOBAL(mouse_sensitivity)
        LOAD_GLOBAL(mouse_smoothness)
        LOAD_GLOBAL(smoothness_camera)
        LOAD_GLOBAL(shake_x)
        LOAD_GLOBAL(shake_y)
        LOAD_GLOBAL(walkspeed_speed)
        LOAD_GLOBAL(JumpPower)
        LOAD_GLOBAL(camera_prediction_x)
        LOAD_GLOBAL(camera_prediction_y)
        LOAD_GLOBAL(max_aimbot_distance)
        LOAD_GLOBAL(visuals::fog_start)
        LOAD_GLOBAL(visuals::fog_end)
        LOAD_GLOBAL(visuals::crosshair_size)
        LOAD_GLOBAL(visuals::crosshair_gap)
        LOAD_GLOBAL(visuals::crosshair_gapSpeed)
        LOAD_GLOBAL(visuals::crosshair_thickness)
        LOAD_GLOBAL(visuals::crosshair_baseSpeed)
        LOAD_GLOBAL(visuals::crosshair_fadeDuration)
        LOAD_GLOBAL(free_aim_part)
        LOAD_GLOBAL(aimpart)
        LOAD_GLOBAL(aimbot_mode)
        LOAD_GLOBAL(aimbot_easing_style)
        LOAD_GLOBAL(aimbot_type)
        LOAD_GLOBAL(chamstype)
        LOAD_GLOBAL(visuals::crosshair_styleIdx)
        LOAD_GLOBAL(visuals::crosshair_gapTween)

        LOAD_GLOBAL(custom_models_enabled)
        if (config.contains("custom_models_path")) storage::custom_models_path = config["custom_models_path"].get<std::string>();

        LOAD_GLOBAL(walkspeed_mode)
        LOAD_GLOBAL(jumppower_mode)
        LOAD_GLOBAL(hitbox_expander::enabled)
        LOAD_GLOBAL(hitbox_expander::custom_models)
        LOAD_GLOBAL(hitbox_expander::cancollide)
        LOAD_GLOBAL(hitbox_expander::size_x)
        LOAD_GLOBAL(hitbox_expander::size_y)
        LOAD_GLOBAL(hitbox_expander::size_z)
        LOAD_GLOBAL(hitbox_expander::visualize)
        LOAD_GLOBAL(headless)
        LOAD_GLOBAL(streamproof)
        LOAD_GLOBAL(watermark_enabled)


        if (config.contains("color_1") && config["color_1"].is_array() && config["color_1"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::color_1[i] = config["color_1"][i].get<float>();
        }
        if (config.contains("color_2") && config["color_2"].is_array() && config["color_2"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::color_2[i] = config["color_2"][i].get<float>();
        }
        if (config.contains("color_5") && config["color_5"].is_array() && config["color_5"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::color_5[i] = config["color_5"][i].get<float>();
        }
        if (config.contains("box_color") && config["box_color"].is_array() && config["box_color"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::box_color[i] = config["box_color"][i].get<float>();
        }
        if (config.contains("box_color1") && config["box_color1"].is_array() && config["box_color1"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::box_color1[i] = config["box_color1"][i].get<float>();
        }
        if (config.contains("distance_color") && config["distance_color"].is_array() && config["distance_color"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::distance_color[i] = config["distance_color"][i].get<float>();
        }
        if (config.contains("tool_esp_color") && config["tool_esp_color"].is_array() && config["tool_esp_color"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::tool_esp_color[i] = config["tool_esp_color"][i].get<float>();
        }
        if (config.contains("weapon_icon_color") && config["weapon_icon_color"].is_array() && config["weapon_icon_color"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::weapon_icon_color[i] = config["weapon_icon_color"][i].get<float>();
        }
        if (config.contains("health_bar_color") && config["health_bar_color"].is_array() && config["health_bar_color"].size() == 3) {
            for (int i = 0; i < 3; ++i)
                storage::health_bar_color[i] = config["health_bar_color"][i].get<float>();
        }
        if (config.contains("glow_col_dist") && config["glow_col_dist"].is_array() && config["glow_col_dist"].size() == 3) {
            for (int i = 0; i < 3; ++i)
                storage::glow_col_dist[i] = config["glow_col_dist"][i].get<float>();
        }
        if (config.contains("dot_color") && config["dot_color"].is_array() && config["dot_color"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::dot_color[i] = config["dot_color"][i].get<float>();
        }
        if (config.contains("chams_color") && config["chams_color"].is_array() && config["chams_color"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::chams_color[i] = config["chams_color"][i].get<float>();
        }
        if (config.contains("glow_box_color") && config["glow_box_color"].is_array() && config["glow_box_color"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::glow_box_color[i] = config["glow_box_color"][i].get<float>();
        }
        if (config.contains("fill_box_gradient_color1") && config["fill_box_gradient_color1"].is_array() && config["fill_box_gradient_color1"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::fill_box_gradient_color1[i] = config["fill_box_gradient_color1"][i].get<float>();
        }
        if (config.contains("fill_box_gradient_color2") && config["fill_box_gradient_color2"].is_array() && config["fill_box_gradient_color2"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::fill_box_gradient_color2[i] = config["fill_box_gradient_color2"][i].get<float>();
        }
        if (config.contains("tracers_color") && config["tracers_color"].is_array() && config["tracers_color"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::tracers_color[i] = config["tracers_color"][i].get<float>();
        }
        

        if (config.contains("r3dboxcolor") && config["r3dboxcolor"].is_array() && config["r3dboxcolor"].size() == 3) {
            for (int i = 0; i < 3; ++i)
                globals::r3dboxcolor[i] = config["r3dboxcolor"][i].get<float>();
        }
        if (config.contains("box_filled_color") && config["box_filled_color"].is_array() && config["box_filled_color"].size() == 3) {
            for (int i = 0; i < 3; ++i)
                globals::box_filled_color[i] = config["box_filled_color"][i].get<float>();
        }
        if (config.contains("sonar_color") && config["sonar_color"].is_array() && config["sonar_color"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                globals::sonar_color[i] = config["sonar_color"][i].get<float>();
        }
        if (config.contains("sonar_dot_color") && config["sonar_dot_color"].is_array() && config["sonar_dot_color"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                globals::sonar_dot_color[i] = config["sonar_dot_color"][i].get<float>();
        }
        if (config.contains("snipline") && config["snipline"].is_array() && config["snipline"].size() == 3) {
            for (int i = 0; i < 3; ++i)
                globals::snipline[i] = config["snipline"][i].get<float>();
        }
        
        if (config.contains("visuals_fog_color") && config["visuals_fog_color"].is_array() && config["visuals_fog_color"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::visuals::fog_color[i] = config["visuals_fog_color"][i].get<float>();
        }
        if (config.contains("visuals_crosshair_color") && config["visuals_crosshair_color"].is_array() && config["visuals_crosshair_color"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::visuals::crosshair_color[i] = config["visuals_crosshair_color"][i].get<float>();
        }
        if (config.contains("hitbox_expander_visualize_color") && config["hitbox_expander_visualize_color"].is_array() && config["hitbox_expander_visualize_color"].size() == 4) {
            for (int i = 0; i < 4; ++i)
                storage::hitbox_expander::visualize_color[i] = config["hitbox_expander_visualize_color"][i].get<float>();
        }

}


