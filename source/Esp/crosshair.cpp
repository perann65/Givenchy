#include "crosshair.h"
#include "esp.h"
#include "../storage/include.h"
#include "../aimbot/silent.h"
#include <Windows.h>
#include <cmath>
#include <algorithm>

namespace crosshair {
    void render() {
        if (!storage::visuals::crosshair_enabled)
            return;
        if (!GetForegroundWindow())
            return;

        static float fadeParam = 0.0f;
        static int lastStyle = storage::visuals::crosshair_styleIdx;
        static float currentSpeed = 0.0f;
        static float angle = 0.0f;
        static ImVec2 lastPos = ImVec2(0, 0);

        float time = ImGui::GetTime();
        float dt = ImGui::GetIO().DeltaTime;
        POINT pt;

        GetCursorPos(&pt);
        ScreenToClient(GetForegroundWindow(), &pt);
        ImVec2 mpos{ (float)pt.x, (float)pt.y };

        bool hasSilentTarget = false;
        ImVec2 silentTargetPos = mpos;
        
        if (g_silent_aim_locked && g_silent_data_ready && g_silent_partpos.x > 0.0f && g_silent_partpos.y > 0.0f &&
            g_silent_partpos.x < 10000.0f && g_silent_partpos.y < 10000.0f) {
            // Use the cached silent aim screen position directly
            silentTargetPos = ImVec2(g_silent_partpos.x, g_silent_partpos.y);
            hasSilentTarget = true;
        }
        else if (storage::free_aim && storage::silentaimkeybind.enabled && silentaim_target.address != 0) {
            Engine::Instance headPart = silentaim_target.head;
            if (headPart.address != 0) {
                Engine::Vector3 headPos = headPart.GetPartPos();
                
                Engine::Instance visualengine = storage::visualengine;
                Engine::Vector2 dimensions = visualengine.GetDimensions();
                Engine::Matrix4x4 viewMatrix = visualengine.GetViewMatrix();
                Engine::Vector2 screenPos = Engine::WorldToScreen(headPos, dimensions, viewMatrix);
                
                if (screenPos.x != -1.0f && screenPos.y != -1.0f) {
                    silentTargetPos = ImVec2(screenPos.x, screenPos.y);
                    hasSilentTarget = true;
                }
            }
        }
        
        float lerpSpeed = 5.0f;
        ImVec2 targetPos = hasSilentTarget ? silentTargetPos : mpos;
        mpos.x = lastPos.x + (targetPos.x - lastPos.x) * std::clamp(lerpSpeed * dt, 0.0f, 1.0f);
        mpos.y = lastPos.y + (targetPos.y - lastPos.y) * std::clamp(lerpSpeed * dt, 0.0f, 1.0f);
        lastPos = mpos;

        if (storage::visuals::crosshair_styleIdx != lastStyle) {
            fadeParam = 0.0f;
            lastStyle = storage::visuals::crosshair_styleIdx;
        }

        float targetSpeed = storage::visuals::crosshair_baseSpeed * 0.5f;
        switch (storage::visuals::crosshair_styleIdx) {
        case 0: // Static
            targetSpeed = storage::visuals::crosshair_baseSpeed * 0.5f;
            fadeParam = 0.0f;
            break;
        case 1: // Pulse
            fadeParam = std::clamp(fadeParam + dt / storage::visuals::crosshair_fadeDuration, 0.0f, 1.0f);
            targetSpeed = storage::visuals::crosshair_baseSpeed * (0.1f + 0.9f * (fadeParam * fadeParam));
            break;
        }

        const float accel = 5.0f;
        currentSpeed += (targetSpeed - currentSpeed) * std::clamp(accel * dt, 0.0f, 1.0f);
        angle += currentSpeed * (3.1415926f / 180.0f) * dt;
        if (angle > 6.2831853f) angle -= 6.2831853f;

        float showGap = storage::visuals::crosshair_gap;
        if (storage::visuals::crosshair_gapTween) {
            float raw = fmodf(time * storage::visuals::crosshair_gapSpeed, 2.0f);
            float e = raw < 1.0f ? (1.0f - (1.0f - raw) * (1.0f - raw)) : 1.0f - ((raw - 1.0f) * (raw - 1.0f));
            showGap = storage::visuals::crosshair_gap * e;
        }

        ImDrawList* dl = ImGui::GetForegroundDrawList();
        
        ImGui::PushFont(Visualize.visitor);
        
        ImU32 colLine = IM_COL32(
            (int)(storage::visuals::crosshair_color[0] * 255),
            (int)(storage::visuals::crosshair_color[1] * 255),
            (int)(storage::visuals::crosshair_color[2] * 255),
            (int)(storage::visuals::crosshair_color[3] * 255)
        );
        ImU32 colOut = IM_COL32(0, 0, 0, 255);
        float thick = storage::visuals::crosshair_thickness;

        for (int i = 0; i < 4; ++i) {
            float a = angle + i * 3.1415926f * 0.5f;
            ImVec2 d{ cosf(a), sinf(a) };
            ImVec2 p0{ mpos.x + d.x * showGap, mpos.y + d.y * showGap };
            ImVec2 p1{ mpos.x + d.x * (showGap + storage::visuals::crosshair_size),
                    mpos.y + d.y * (showGap + storage::visuals::crosshair_size) };

            for (int dx = -1; dx <= 1; ++dx)
                for (int dy = -1; dy <= 1; ++dy)
                    if (dx || dy)
                        dl->AddLine({ p0.x + dx, p0.y + dy },
                            { p1.x + dx, p1.y + dy },
                            colOut, thick);

            dl->AddLine(p0, p1, colLine, thick);
        }

        const char* txt = "Givenchy";
        const char* xyz = ".WTF";
        const char* GivenchyOnly = "Givenchy";

        float wordW = ImGui::CalcTextSize(txt).x;
        float xyzW = ImGui::CalcTextSize(xyz).x;
        float GivenchyOnlyW = ImGui::CalcTextSize(GivenchyOnly).x;
        float totalW = wordW + xyzW;

        bool showFull = true;
        float tweenProgress = 1.0f;
        float currentWordW = wordW;
        float currentXyzW = xyzW;
        float currentTotalW = currentWordW + currentXyzW;

        ImVec2 base{ mpos.x - currentTotalW * 0.5f, mpos.y + showGap + storage::visuals::crosshair_size + 4 };

        ImVec2 GivenchyPos = base;

        ImU32 colW = IM_COL32(255, 255, 255, 255);
        ImU32 colM = IM_COL32(255, 255, 0, 255);

        ImU32 outlineColor = IM_COL32(0, 0, 0, 255);
        
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                if (dx || dy) {
                    dl->AddText(ImVec2(GivenchyPos.x + dx, GivenchyPos.y + dy), outlineColor, GivenchyOnly);
                }
            }
        }
        
        dl->AddText(GivenchyPos, colW, GivenchyOnly);
        
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                if (dx || dy) {
                    dl->AddText(ImVec2(GivenchyPos.x + GivenchyOnlyW + dx, GivenchyPos.y + dy), outlineColor, xyz);
                }
            }
        }
        ImU32 accentFadeColor = IM_COL32(255, 255, 0, 255);
        dl->AddText(ImVec2(GivenchyPos.x + GivenchyOnlyW, GivenchyPos.y), accentFadeColor, xyz);
        
        ImGui::PopFont();
    }
}
