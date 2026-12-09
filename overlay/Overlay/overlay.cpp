#define IMGUI_DEFINE_MATH_OPERATORS

#include "overlay.hpp"
#include <dwmapi.h>

#include "tahoma.h"
#include "../../source/Esp/visitor.h"
#include "../../source/Esp/WeaponIcon.hpp"
#include <filesystem>
#include <windows.h>
#include <tlhelp32.h>
#include <iostream>
#include <string>
#include <cctype>
#include <algorithm>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "image.h"
#include "seekinblood.h"
#include <stack>
#include <unordered_set>

#ifdef max
#undef max
#endif
#include "../ckeybind/keybind.hpp"

#ifdef min
#undef min
#endif

#include <algorithm>

#include "../../source/storage/Globals.hpp"
#include "../../source/storage/include.h"
#include "../xorstr/xorstr.hpp"
#include "../imgui/backends/imgui_impl_win32.h"
#include "../imgui/misc/freetype/imgui_freetype.h"
#include "../gui/settings/functions.h"
#include "../imgui/imgui_impl_dx11.h"
#include "../../source/Esp/esp.h"
#include "../Overlay/gui2.h"
#include "../../source/Players/offsets.hpp"
#include "../../source/mem_module/memory.hpp"

bool targethudnigga = false;

void RenderWatermark() {
	if (!storage::watermark_enabled)
		return;

	ImGuiIO& io = ImGui::GetIO();

	std::string server_ip = "N/A";
	std::string server_port = "N/A";
	if (storage::datamodel.address) {
		uintptr_t server_ip_addr = storage::datamodel.address + Offsets::DataModel::ServerIP;
		uintptr_t string_ptr = mem::read<uintptr_t>(server_ip_addr);
		
		std::string full_server_string = "";
		
		if (string_ptr && is_valid_address(string_ptr)) {
			full_server_string = mem::fetchstring(string_ptr);
		}
		
		if (full_server_string.empty() || full_server_string == "Unable to read displayname") {
			if (is_valid_address(server_ip_addr)) {
				full_server_string = mem::fetchstring(server_ip_addr);
			}
		}
		
		if (!full_server_string.empty() && full_server_string != "Unable to read displayname") {
			full_server_string.erase(std::remove(full_server_string.begin(), full_server_string.end(), '\0'), full_server_string.end());
			full_server_string.erase(std::remove_if(full_server_string.begin(), full_server_string.end(), 
				[](char c) { 
					if (std::isprint(c)) {
						return !(std::isdigit(c) || c == '.' || c == ':' || c == '|' || std::isalnum(c));
					}
					return true;
				}), full_server_string.end());
			
			size_t colon_pos = full_server_string.find(':');
			if (colon_pos != std::string::npos && colon_pos > 0 && colon_pos < full_server_string.length() - 1) {
				server_ip = full_server_string.substr(0, colon_pos);
				server_port = full_server_string.substr(colon_pos + 1);
				server_ip.erase(0, server_ip.find_first_not_of(" \t"));
				server_ip.erase(server_ip.find_last_not_of(" \t") + 1);
				server_port.erase(0, server_port.find_first_not_of(" \t"));
				server_port.erase(server_port.find_last_not_of(" \t") + 1);
			}
			else {
				size_t pipe_pos = full_server_string.find('|');
				if (pipe_pos != std::string::npos && pipe_pos > 0 && pipe_pos < full_server_string.length() - 1) {
					server_ip = full_server_string.substr(0, pipe_pos);
					server_port = full_server_string.substr(pipe_pos + 1);
					server_ip.erase(0, server_ip.find_first_not_of(" \t"));
					server_ip.erase(server_ip.find_last_not_of(" \t") + 1);
					server_port.erase(0, server_port.find_first_not_of(" \t"));
					server_port.erase(server_port.find_last_not_of(" \t") + 1);
				} else {
					server_ip = full_server_string;
				}
			}
		}
		
		if (server_ip.empty() || server_ip == "Unable to read displayname") {
			server_ip = "N/A";
		}
		if (server_port.empty()) {
			server_port = "N/A";
		}
	}

	float padding = 10.0f;
	
	ImFont* font = Visualize.visitor ? Visualize.visitor : ImGui::GetFont();
	float font_size = 9.0f;
	
	std::string full_text = "givenchy - release | SERVER IP : " + server_ip + " | PORT : " + server_port;
	float calculated_width = font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, full_text.c_str()).x + 20.0f; 
	float watermark_width = std::min(calculated_width, io.DisplaySize.x * 0.85f);
	
	ImVec2 watermark_pos = ImVec2((io.DisplaySize.x - watermark_width) * 0.5f, padding);
	ImVec2 watermark_size = ImVec2(watermark_width, 30.0f);

	ImGui::SetNextWindowPos(watermark_pos, ImGuiCond_Always);
	ImGui::SetNextWindowSize(watermark_size, ImGuiCond_Always);

	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));

	ImGui::Begin("##Watermark", nullptr,
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoInputs);

	ImDrawList* draw_list = ImGui::GetWindowDrawList();
	ImVec2 window_pos = ImGui::GetWindowPos();
	ImVec2 window_size = ImGui::GetWindowSize();

	ImU32 yellow_color = IM_COL32(255, 255, 0, 255);
	ImU32 white_color = IM_COL32(255, 255, 255, 255);
	ImU32 dark_bg = IM_COL32(30, 30, 30, 240);

	draw_list->AddRectFilled(window_pos, ImVec2(window_pos.x + window_size.x, window_pos.y + window_size.y), dark_bg, 6.0f);
	draw_list->AddRect(window_pos, ImVec2(window_pos.x + window_size.x, window_pos.y + window_size.y), yellow_color, 6.0f, 0, 1.0f);

	float text_padding = 10.0f;
	float vertical_center = window_pos.y + window_size.y * 0.5f;
	float text_y = vertical_center - font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, "A").y * 0.5f;
	float current_x = window_pos.x + text_padding;

	draw_list->AddText(font, font_size, ImVec2(current_x, text_y), white_color, "givenchy");
	current_x += font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, "givenchy").x;
	draw_list->AddText(font, font_size, ImVec2(current_x, text_y), white_color, " - ");
	current_x += font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, " - ").x;
	draw_list->AddText(font, font_size, ImVec2(current_x, text_y), yellow_color, "release");
	current_x += font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, "release").x;

	draw_list->AddText(font, font_size, ImVec2(current_x, text_y), white_color, " | ");
	current_x += font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, " | ").x;

	draw_list->AddText(font, font_size, ImVec2(current_x, text_y), white_color, "SERVER IP : ");
	current_x += font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, "SERVER IP : ").x;
	draw_list->AddText(font, font_size, ImVec2(current_x, text_y), yellow_color, server_ip.c_str());
	current_x += font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, server_ip.c_str()).x;

	draw_list->AddText(font, font_size, ImVec2(current_x, text_y), white_color, " | ");
	current_x += font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, " | ").x;

	draw_list->AddText(font, font_size, ImVec2(current_x, text_y), white_color, "PORT : ");
	current_x += font->CalcTextSizeA(font_size, FLT_MAX, 0.0f, "PORT : ").x;
	draw_list->AddText(font, font_size, ImVec2(current_x, text_y), yellow_color, server_port.c_str());

	ImGui::End();
	ImGui::PopStyleColor(1);
	ImGui::PopStyleVar(3);
}

void TargetHud() {
	if (!targethudnigga)
		return;
	if (storage::aimbotkeybind.enabled && aimbot_target.address) {
		static ImVec2 targethudpos = ImVec2(GetSystemMetrics(SM_CXSCREEN) / 2 - 90, GetSystemMetrics(SM_CYSCREEN) / 2 + 120);
		ImGui::SetNextWindowPos(targethudpos, ImGuiCond_Always);
		ImGui::SetNextWindowSize(ImVec2(180, 100), ImGuiCond_Always);

		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.12f, 0.12f, 0.12f, 1.00f));
		ImGui::Begin("##Targethud", nullptr,
			ImGuiWindowFlags_NoCollapse |
			ImGuiWindowFlags_NoScrollbar |
			ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoResize);

		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.12f, 0.12f, 0.12f, 1.00f));

		ImGui::BeginChild("##ESPsssasdasdasdasd222PPPP", ImVec2(0, 0), ImGuiChildFlags_Border);
		ImGui::PopStyleColor();
		ImGui::BeginChild("##ESPPsssasdasdasdPPP222", ImVec2(0, 0), ImGuiChildFlags_Border);
		std::string name = aimbot_target.name;
		float health = aimbot_target.health;
		std::string tool = "None";

		if (aimbot_target.currentToolName.length() > 0)
			tool = aimbot_target.currentToolName;
		else if (aimbot_target.tool.address)
			tool = aimbot_target.tool.GetName();
		float distance = (storage::camera.GetCameraPos() - aimbot_target.rootPart.GetPartPos()).magnitude();
		distance = roundf(distance * 100) / 100;

		char distanceStr[32];
		sprintf_s(distanceStr, "%.0fm", distance);


		std::string distanceString = std::string(distanceStr);


		ImGui::Text("%s", name);
		ImGui::ProgressBar(health / aimbot_target.maxhealth, ImVec2(ImGui::GetContentRegionAvail().x, 15));
		ImGui::Text("Tool: [%s]", tool.c_str());
		ImGui::Text("Distance: [%s]", distanceString.c_str());
		ImGui::EndChild();
		ImGui::End();
		ImGui::PopStyleColor();


	}
}



bool Keybind(keybind* keybind, const ImVec2& size_arg = ImVec2(0, 0), bool clicked = false, ImGuiButtonFlags flags = 0)
{
	ImGuiWindow* window = ImGui::GetCurrentWindow();
	if (window->SkipItems)
		return false;

	ImGuiContext& g = *GImGui;
	const ImGuiStyle& style = g.Style;
	const ImGuiID id = window->GetID(keybind->get_name().c_str());
	const ImVec2 label_size = ImGui::CalcTextSize(keybind->get_name().c_str(), NULL, true);

	ImVec2 pos = window->DC.CursorPos;
	if ((flags & ImGuiButtonFlags_AlignTextBaseLine) &&
		style.FramePadding.y <
		window->DC.CurrLineTextBaseOffset)

		pos.y += window->DC.CurrLineTextBaseOffset - style.FramePadding.y;
	ImVec2 size = ImGui::CalcItemSize(
		size_arg, label_size.x + style.FramePadding.x * 2.0f, label_size.y + style.FramePadding.y * 2.0f);

	const ImRect bb(pos, pos + size);
	ImGui::ItemSize(size, style.FramePadding.y);
	if (!ImGui::ItemAdd(bb, id))
		return false;


	bool hovered, held;
	bool pressed = ImGui::ButtonBehavior(bb, id, &hovered, &held, flags);

	bool value_changed = false;
	int key = keybind->key;

	auto io = ImGui::GetIO();

	std::string name = keybind->get_key_name();

	if (keybind->waiting_for_input)
		name = "[...]";

	if (ImGui::GetIO().MouseClicked[0] && hovered)
	{
		if (g.ActiveId == id)
		{
			keybind->waiting_for_input = true;
		}
	}
	else if (ImGui::GetIO().MouseClicked[1] && hovered)
	{
		ImGui::OpenPopup(keybind->get_name().c_str());
	}
	else if (ImGui::GetIO().MouseClicked[0] && !hovered)
	{
		if (g.ActiveId == id)
			ImGui::ClearActiveID();
	}

	if (keybind->waiting_for_input)
	{
		if (ImGui::GetIO().MouseClicked[0] && !hovered)
		{
			keybind->key = VK_LBUTTON;

			ImGui::ClearActiveID();
			keybind->waiting_for_input = false;
		}
		else
		{
			if (keybind->set_key())
			{
				ImGui::ClearActiveID();
				keybind->waiting_for_input = false;
			}
		}
	}

	ImVec4 textcolor = ImLerp(ImVec4(201 / 255.f, 204 / 255.f, 210 / 255.f, 1.f), ImVec4(1.0f, 1.0f, 1.0f, 1.f), 1.f);



	window->DrawList->AddText(
		bb.Min +
		ImVec2(
			size_arg.x / 2 - ImGui::CalcTextSize(name.c_str()).x / 2,
			size_arg.y / 2 - ImGui::CalcTextSize(name.c_str()).y / 2),
		ImGui::GetColorU32(ImGui::GetStyleColorVec4(ImGuiCol_Text)),
		name.c_str());

	ImGuiWindowFlags window_flags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_Popup |
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoScrollbar;
	ImGui::SetNextWindowPos(pos + ImVec2(0, size_arg.y - 1));
	ImGui::SetNextWindowSize(ImVec2(56, 67));


	if (ImGui::BeginPopup(keybind->get_name().c_str(), 0))
	{
		ImGui::BeginGroup();
		{
			if (ImGui::Selectable(XorStr("Hold"), keybind->type == keybind::HOLD))
				keybind->type = keybind::HOLD;
			if (ImGui::Selectable(XorStr("Toggle"), keybind->type == keybind::TOGGLE))
				keybind->type = keybind::TOGGLE;
			if (ImGui::Selectable(XorStr("Always"), keybind->type == keybind::ALWAYS))
				keybind->type = keybind::ALWAYS;
		}
		ImGui::EndGroup();

		ImGui::EndPopup();
	}
	return pressed;
}

bool overlay::fullsc(HWND windowHandle)
{
	MONITORINFO monitorInfo = { sizeof(MONITORINFO) };
	if (GetMonitorInfo(MonitorFromWindow(windowHandle, MONITOR_DEFAULTTOPRIMARY), &monitorInfo))
	{
		RECT windowRect;
		if (GetWindowRect(windowHandle, &windowRect))
		{
			return windowRect.left == monitorInfo.rcMonitor.left
				&& windowRect.right == monitorInfo.rcMonitor.right
				&& windowRect.top == monitorInfo.rcMonitor.top
				&& windowRect.bottom == monitorInfo.rcMonitor.bottom;
		}
	}
}

bool DrawMultiCombo(const char* label, const std::vector<std::string>& items, std::vector<bool>& selections)
{
	ImGuiContext& g = *GImGui;

	std::string preview;
	for (size_t i = 0; i < items.size(); ++i) {
		if (selections[i]) {
			if (!preview.empty())
				preview += ", ";
			preview += items[i];
		}
	}
	if (preview.empty())
		preview = "Select items";

	if (!ImGui::BeginCombo(label, preview.c_str(), ImGuiComboFlags_None))
		return false;

	bool value_changed = false;

	for (size_t i = 0; i < items.size(); ++i) {
		ImGui::PushID(static_cast<int>(i));
		bool selected = selections[i];
		if (ImGui::Selectable(items[i].c_str(), selected)) {
			selections[i] = !selected;
			value_changed = true;
		}
		ImGui::PopID();
	}

	ImGui::EndCombo();

	if (value_changed)
		ImGui::MarkItemEdited(g.LastItemData.ID);

	return value_changed;
}

void render_fullscreen_background(HWND hwnd, float alpha, float blurAmount) {



	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, alpha));
	ImGui::SetNextWindowPos(ImVec2(0, 0));
	ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
	ImGui::Begin("background", nullptr,
		ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings);
	ImGui::End();
	ImGui::PopStyleColor();
}

bool overlay::render() {

	ImGui_ImplWin32_EnableDpiAwareness();

	WNDCLASSEX wc;
	wc.cbClsExtra = NULL;
	wc.cbSize = sizeof(WNDCLASSEX);
	wc.cbWndExtra = NULL;
	wc.hbrBackground = (HBRUSH)CreateSolidBrush(RGB(0, 0, 0));
	wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
	wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
	wc.hIconSm = LoadIcon(nullptr, IDI_APPLICATION);
	wc.hInstance = GetModuleHandle(nullptr);
	wc.lpfnWndProc = window_proc;
	wc.lpszClassName = TEXT("feshgvgavshfagfvd");
	wc.lpszMenuName = nullptr;
	wc.style = CS_VREDRAW | CS_HREDRAW;

	RegisterClassEx(&wc);
	const HWND hw = CreateWindowEx(WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE, wc.lpszClassName, TEXT("sdwdadsgf"),
		WS_POPUP, 0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), nullptr, nullptr, wc.hInstance, nullptr);

	SetLayeredWindowAttributes(hw, 0, 255, LWA_ALPHA);
	const MARGINS margin = { -1 };
	DwmExtendFrameIntoClientArea(hw, &margin);

	if (!create_device_d3d(hw))
	{
		cleanup_device_d3d();
		UnregisterClass(wc.lpszClassName, wc.hInstance);
		return false;
	}

	SetWindowPos(hw, HWND_TOP, 0, 0, 1, 1, SWP_NOZORDER | SWP_SHOWWINDOW);
	UpdateWindow(hw);


	ImGui::CreateContext();
	ImGui::StyleColorsDark();
	ImGuiIO& io = ImGui::GetIO();
	auto config = ImFontConfig();
	config.FontDataOwnedByAtlas = false;
	config.FontBuilderFlags = ImGuiFreeTypeBuilderFlags_ForceAutoHint;

	gui->init_static(io, &config);
	ImFontConfig FontConfig;
	FontConfig.FontDataOwnedByAtlas = false;

	const ImWchar* Ranges = io.Fonts->GetGlyphRangesDefault();

	ImFontConfig smallestPixelConfig;
	smallestPixelConfig.OversampleH = 8;
	smallestPixelConfig.OversampleV = 8;
	smallestPixelConfig.PixelSnapH = false;
	smallestPixelConfig.FontDataOwnedByAtlas = false;
	
	Visualize.visitor = io.Fonts->AddFontFromMemoryTTF(
		rawData,
		sizeof(rawData),
		9.0f,
		&smallestPixelConfig,
		Ranges
	);
	
	if (!Visualize.visitor) {
		Visualize.visitor = io.Fonts->AddFontDefault();
		OutputDebugStringA("Failed to load embedded font, using default font\n");
	} else {
		OutputDebugStringA("Successfully loaded embedded font\n");
	}

	ImFontConfig weaponIconConfig;
	weaponIconConfig.OversampleH = 3;
	weaponIconConfig.OversampleV = 3;
	weaponIconConfig.FontDataOwnedByAtlas = false;
	
	Visualize.weapon_icon_font = io.Fonts->AddFontFromMemoryTTF(
		(void*)cs_icon,
		sizeof(cs_icon),
		20.0f,
		&weaponIconConfig
	);
	
	if (!Visualize.weapon_icon_font) {
		OutputDebugStringA("Failed to load weapon icon font\n");
	} else {
		OutputDebugStringA("Successfully loaded weapon icon font\n");
	}
	ImGui_ImplWin32_Init(hw);
	ImGui_ImplDX11_Init(d3d11_device, d3d11_device_context);

	const ImVec4 clear_color = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);
	static ImFont* pixelatedFont{ NULL };
	bool draw = true;
	bool streamable = false;
	bool player_list = false;
	static bool performanceMode = true;
	std::string selectedPlayer;
	bool keybind_list = false;
	bool followSelectedPlayer = false;
	bool isFollowThreadRunning = false;
	bool esp_preview = false;
	std::thread followThread;
	bool done = false;
	bool ex = false;
	int tab = 0;
	int esptype = 0;

	ImGui::StyleColorsDark(); 

	ImFontConfig font_cfg;
	font_cfg.FontDataOwnedByAtlas = false;

	int font = 0; 
	ImFont* selectedFont = nullptr;

	if (font == 0) {
		selectedFont = io.Fonts->AddFontFromMemoryTTF(rawData292976, sizeof(rawData292976), 13.0f, &font_cfg, io.Fonts->GetGlyphRangesJapanese());
	}
	unsigned char* rgba_data = stbi_load_from_memory(image_data, sizeof(image_data), &image_width, &image_height, &channels, 4);

	ID3D11ShaderResourceView* mytexture = nullptr;

	D3D11_TEXTURE2D_DESC desc = {};
	desc.Width = image_width;
	desc.Height = image_height;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_DEFAULT;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	D3D11_SUBRESOURCE_DATA subResource = {};
	subResource.pSysMem = rgba_data;
	subResource.SysMemPitch = image_width * 4;

	ID3D11Texture2D* pTexture = nullptr;
	HRESULT hr = d3d11_device->CreateTexture2D(&desc, &subResource, &pTexture);
	if (SUCCEEDED(hr))
	{
		D3D11_SHADER_RESOURCE_VIEW_DESC srcDesc = {};
		srcDesc.Format = desc.Format;
		srcDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		srcDesc.Texture2D.MostDetailedMip = 0;
		srcDesc.Texture2D.MipLevels = 1;

		hr = d3d11_device->CreateShaderResourceView(pTexture, &srcDesc, &mytexture);
		pTexture->Release();
	}

	stbi_image_free(rgba_data);


	while (!done)
	{


		MSG msg;
		while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
		{
			::TranslateMessage(&msg);
			::DispatchMessage(&msg);
			if (msg.message == WM_QUIT)
				done = true;
		}
		if (done) break;

		move_window(hw);

		if (gui->reinit_static(io, &config))
			ImGui_ImplDX11_CreateDeviceObjects();

		if (GetAsyncKeyState(storage::menukeybind.key) & 1)
			draw = !draw;

		ImGui_ImplDX11_NewFrame();
		ImGui_ImplWin32_NewFrame();
		ImGui::NewFrame();

		ImGuiStyle& style = ImGui::GetStyle();
		ImGuiIO& io = ImGui::GetIO();

		hooks::esp();

			std::string name = storage::players.GetLocalPlayer().GetModelInstance().GetDisplayName();

			if (selectedFont)
				ImGui::PushFont(selectedFont);

			if (keybind_list)
			{
			bool espEnabled =
				storage::visuals::box ||
				storage::visuals::tracers ||
				storage::tool_esp ||
				storage::weapon_icon_esp ||
				storage::name_esp ||
				storage::visuals::distance ||
				storage::visuals::health_bar ||
					storage::visuals::chams;
				ImGui::SetNextWindowPos(ImVec2(10, 50), ImGuiCond_Always);
				int visibleLines = 0;
				if (storage::aimbotkeybind.get_key_name() != "[-]");
				if (storage::silentaimkeybind.get_key_name() != "[-]") visibleLines++;
				if (storage::speedkeybind.get_key_name() != "[-]") visibleLines++;
				if (storage::jumppowerkeybind.get_key_name() != "[-]") visibleLines++;
				float baseHeight = 80.0f; 

				float extraHeight = visibleLines * 16.0f; 
				if (espEnabled)
					extraHeight += 17.0f;  
				float totalHeight = baseHeight + extraHeight;

				ImGui::SetNextWindowSize(ImVec2(180, totalHeight));
				ImGui::Begin("##Keybind", nullptr,
					ImGuiWindowFlags_NoTitleBar |
					ImGuiWindowFlags_NoResize |
					ImGuiWindowFlags_AlwaysAutoResize |
					ImGuiWindowFlags_NoMove |
					ImGuiWindowFlags_NoSavedSettings |
					ImGuiWindowFlags_NoInputs  );
				ImGui::Text("Keybinds");
				ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.12f, 0.12f, 0.12f, 1.00f));

				ImGui::BeginChild("##ESPPPPP", ImVec2(0, 0), ImGuiChildFlags_Border);
				ImGui::PopStyleColor(); 
				ImGui::BeginChild("##ESPPPPP2", ImVec2(0, 0), ImGuiChildFlags_Border);

			
				if (storage::aimbotkeybind.get_key_name() != "[-]") {
					const char* mode = (storage::aimbotkeybind.type == 1) ? "[Hold]" :
						(storage::aimbotkeybind.type == 0) ? "[Toggle]" :
						(storage::aimbotkeybind.type == 2) ? "[Always]" :
						"[Unknown]";
					ImGui::Text("Aimbot - %s %s", storage::aimbotkeybind.get_key_name().c_str(), mode);
				}

				if (storage::silentaimkeybind.get_key_name() != "[-]") {
					const char* mode = (storage::silentaimkeybind.type == 1) ? "[Hold]" :
						(storage::silentaimkeybind.type == 0) ? "[Toggle]" :
						(storage::silentaimkeybind.type == 2) ? "[Always]" :
						"[Unknown]";;
					ImGui::Text("Silent Aim - %s %s", storage::silentaimkeybind.get_key_name().c_str(), mode);
				}


				if (storage::speedkeybind.get_key_name() != "[-]") {
					const char* mode = (storage::speedkeybind.type == 1) ? "[Hold]" :
						(storage::speedkeybind.type == 0) ? "[Toggle]" :
						(storage::speedkeybind.type == 2) ? "[Always]" :
						"[Unknown]";
					ImGui::Text("Walkspeed - %s %s", storage::speedkeybind.get_key_name().c_str(), mode);
				}

				if (storage::jumppowerkeybind.get_key_name() != "[-]") {
					const char* mode = (storage::jumppowerkeybind.type == 1) ? "[Hold]" :
						(storage::jumppowerkeybind.type == 0) ? "[Toggle]" :
						(storage::jumppowerkeybind.type == 2) ? "[Always]" :
						"[Unknown]";
					ImGui::Text("JumpPower - %s %s", storage::jumppowerkeybind.get_key_name().c_str(), mode);
				}

				if (espEnabled) {
					ImGui::Text("ESP - [Always]");
				}
				ImGui::End();
		}


		TargetHud();
		RenderWatermark();

			ImGui::PopFont();

			if (draw) {
				gui->render();
			}

			if (storage::streamproof) {
				SetWindowDisplayAffinity(hw, WDA_EXCLUDEFROMCAPTURE);
			}
			else {
				SetWindowDisplayAffinity(hw, WDA_NONE);
			}



			dxgi_swap_chain->Present(0, 0);

		if (storage::playerlist)
		{
			ImGui::Begin("##PlayerList", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse);
			ImGui::Text("Players");
			ImGui::BeginChild("##ESPsssasdasdasdasdPPPP", ImVec2(0, 0), ImGuiChildFlags_Border);
			ImGui::PopStyleColor();
			ImGui::BeginChild("##ESPPsssasdasdasdPPP2", ImVec2(0, 0), ImGuiChildFlags_Border);
			static std::unordered_map<std::string, int> playerStatuses;
			std::vector<std::string> playerNames;
			static std::string selectedPlayer;

			static std::thread followThread;
			static bool isFollowThreadRunning = false;
			static bool followSelectedPlayer = false;


			for (const auto& player : storage::player_cache)
			{
				std::string name = player.name;
				float health = player.health;
				std::string tool = "None";

				if (player.currentToolName.length() > 0)
					tool = player.currentToolName;
				else if (player.tool.address)
					tool = player.tool.GetName();

				bool selected = (selectedPlayer == name);

				if (ImGui::Selectable(name.c_str(), selected)) {
					selectedPlayer = name;
				}

				ImGui::Text("Health: %.0f", health);
				ImGui::Text("Tool: %s", tool.c_str());

			}




			if (!selectedPlayer.empty())
			{

				ImVec2 mainPos = ImGui::GetWindowPos();
				ImVec2 mainSize = ImGui::GetWindowSize();


				ImVec2 detailWindowPos = ImVec2(mainPos.x + mainSize.x + 50.0f, mainPos.y);
				ImVec2 detailWindowSize = ImVec2(250.0f, 200.0f);

				ImGui::SetNextWindowPos(detailWindowPos, ImGuiCond_Always);
				ImGui::SetNextWindowSize(detailWindowSize, ImGuiCond_Always);

				ImGui::Begin("##PlayeasdasdasdasdasdasdasrLIsssst", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse);


				ImGui::Text("Player Details");
				ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.12f, 0.12f, 0.12f, 1.00f));

				ImGui::BeginChild("##ESPsssasdasdasdasdPPPP", ImVec2(0, 0), ImGuiChildFlags_Border);
				ImGui::PopStyleColor();
				ImGui::BeginChild("##ESPPsssasdasdasdPPP2", ImVec2(0, 0), ImGuiChildFlags_Border);

				std::string selectedText = "Selected Player: " + (selectedPlayer.empty() ? "None" : selectedPlayer);
				ImGui::Text(selectedText.c_str());

				if (ImGui::Button("Teleport to", ImVec2(ImGui::GetContentRegionAvail().x / 2.0f, 25))) {
					auto target = storage::players.FindFirstChild(selectedPlayer);
					if (target.address) {
						auto hrp = target.GetModelInstance().FindFirstChild("HumanoidRootPart");
						if (hrp.address) {
							auto localChar = storage::players.GetLocalPlayer().GetModelInstance();
							auto localHRP = localChar.FindFirstChild("HumanoidRootPart");
							if (localHRP.address) {
								localHRP.SetPartPos(hrp.GetPartPos() + Engine::Vector3{ 0, 3.5f, 0 });
							}
						}
					}
				}
				ImGui::SameLine();

				if (ImGui::Button(followSelectedPlayer ? "Unfollow" : "Follow", ImVec2(ImGui::GetContentRegionAvail().x, 25))) {
					followSelectedPlayer = !followSelectedPlayer;

					if (followSelectedPlayer && !isFollowThreadRunning) {
						isFollowThreadRunning = true;
						const std::string targetName = selectedPlayer;

						followThread = std::thread([targetName]() {
							while (followSelectedPlayer) {
								std::this_thread::sleep_for(std::chrono::milliseconds(15));
								auto target = storage::players.FindFirstChild(targetName);
								if (!target.address) continue;

								auto hrp = target.GetModelInstance().FindFirstChild("HumanoidRootPart");
								if (!hrp.address) continue;

								auto localChar = storage::players.GetLocalPlayer().GetModelInstance();
								auto localHRP = localChar.FindFirstChild("HumanoidRootPart");
								if (!localHRP.address) continue;

								localHRP.SetPartPos(hrp.GetPartPos() + Engine::Vector3{ 0, 3.5f, 0 });
							}
							isFollowThreadRunning = false;
							});

						followThread.detach();
					}
				}

				static bool isSpectating = false;
				static std::string spectatingPlayer;

				if (ImGui::Button(isSpectating ? "Un-Spectate" : "Spectate", ImVec2(ImGui::GetContentRegionAvail().x / 2.0f, 25))) {
					if (isSpectating) {
						auto localChar = storage::players.GetLocalPlayer().GetModelInstance();
						auto localHumanoid = localChar.FindFirstChild("Humanoid");
						storage::players.GetLocalPlayer().SpectatePart(localHumanoid.address);
						isSpectating = false;
						spectatingPlayer.clear();
					}
					else {
						auto target = storage::players.FindFirstChild(selectedPlayer);
						if (target.address) {
							auto hrp = target.GetModelInstance().FindFirstChild("Head");
							if (hrp.address) {
								Engine::Instance Camera;
								Camera.SpectatePart(hrp.address);

								isSpectating = true;
								spectatingPlayer = selectedPlayer;
							}
						}
					}
				}

				ImGui::End();
			}

			ImGui::End();
		}



		if (draw)
		{
			SetWindowLong(hw, GWL_EXSTYLE, WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW);
		}
		else
		{
			SetWindowLong(hw, GWL_EXSTYLE, WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW);
		}

		ImGui::Render();
		const float clear_color_with_alpha[4] = { clear_color.x * clear_color.w, clear_color.y * clear_color.w, clear_color.z * clear_color.w, clear_color.w };
		d3d11_device_context->OMSetRenderTargets(1, &d3d11_render_target_view, nullptr);
		d3d11_device_context->ClearRenderTargetView(d3d11_render_target_view, clear_color_with_alpha);
		ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

	}

	init = false;

	ImGui_ImplDX11_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	cleanup_device_d3d();
	DestroyWindow(hw);
	UnregisterClass(wc.lpszClassName, wc.hInstance);
}

void overlay::move_window(HWND hw)
{
	HWND target = FindWindowA(0, XorStr("Roblox"));
	
	if (!target)
	{
		MoveWindow(hw, 0, 0, 0, 0, true);
		return;
	}

	RECT rect;
	GetWindowRect(target, &rect);

	int rsize_x = rect.right - rect.left;
	int rsize_y = rect.bottom - rect.top;

	if (fullsc(target))
	{
		rsize_x += 16;
	}
	else
	{
		rsize_y -= 39;
		rect.left += 4;
		rect.top += 31;
	}

	MoveWindow(hw, rect.left, rect.top, rsize_x, rsize_y, TRUE);
}

bool overlay::create_device_d3d(HWND hw)
{
	DXGI_SWAP_CHAIN_DESC sd;
	ZeroMemory(&sd, sizeof(sd));
	sd.BufferCount = 2;
	sd.BufferDesc.Width = 0;
	sd.BufferDesc.Height = 0;
	sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	sd.BufferDesc.RefreshRate.Numerator = 60;
	sd.BufferDesc.RefreshRate.Denominator = 1;
	sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.OutputWindow = hw;
	sd.SampleDesc.Count = 1;
	sd.SampleDesc.Quality = 0;
	sd.Windowed = TRUE;
	sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

	const UINT create_device_flags = 0;
	D3D_FEATURE_LEVEL d3d_feature_level;
	const D3D_FEATURE_LEVEL feature_level_arr[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };
	HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, create_device_flags, feature_level_arr, 2, D3D11_SDK_VERSION, &sd, &dxgi_swap_chain, &d3d11_device, &d3d_feature_level, &d3d11_device_context);
	if (res == DXGI_ERROR_UNSUPPORTED)
		res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, create_device_flags, feature_level_arr, 2, D3D11_SDK_VERSION, &sd, &dxgi_swap_chain, &d3d11_device, &d3d_feature_level, &d3d11_device_context);
	if (res != S_OK)
		return false;

	create_render_target();
	return true;
}

void overlay::cleanup_device_d3d()
{
	cleanup_render_target();

	if (dxgi_swap_chain)
	{
		dxgi_swap_chain->Release();
		dxgi_swap_chain = nullptr;
	}

	if (d3d11_device_context)
	{
		d3d11_device_context->Release();
		d3d11_device_context = nullptr;
	}

	if (d3d11_device)
	{
		d3d11_device->Release();
		d3d11_device = nullptr;
	}
}

void overlay::create_render_target()
{
	ID3D11Texture2D* d3d11_back_buffer;
	dxgi_swap_chain->GetBuffer(0, IID_PPV_ARGS(&d3d11_back_buffer));
	if (d3d11_back_buffer != nullptr)
	{
		d3d11_device->CreateRenderTargetView(d3d11_back_buffer, nullptr, &d3d11_render_target_view);
		d3d11_back_buffer->Release();
	}
}

void overlay::cleanup_render_target()
{
	if (d3d11_render_target_view)
	{
		d3d11_render_target_view->Release();
		d3d11_render_target_view = nullptr;
	}
}

LRESULT __stdcall overlay::window_proc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
		return true;

	switch (msg)
	{
	case WM_SIZE:
		if (d3d11_device != nullptr && wParam != SIZE_MINIMIZED)
		{
			cleanup_render_target();
			dxgi_swap_chain->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
			create_render_target();
		}
		return 0;

	case WM_SYSCOMMAND:
		if ((wParam & 0xfff0) == SC_KEYMENU)
			return 0;
		break;

	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;

	default:
		break;
	}
	return DefWindowProc(hWnd, msg, wParam, lParam);
}