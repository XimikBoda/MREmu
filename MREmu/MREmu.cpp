#include <iostream>
#include <thread>

#ifdef DEBUG_WINDOW
#include "imgui.h"
#include "imgui-SFML.h"
#endif

#include <SFML/Window.hpp>
#include <SFML/Graphics.hpp>

#include "Memory.h"
#include "Cpu.h"
#include "GDB.h"
#include "Bridge.h"
#include "AppManager.h"
#include "Log.h"
#include "Network.h"
#include "Graphic.h"
#include "Path.h"

#include "Device/Device.h"

#include "MREngine/SIM.h"
#include "MREngine/CharSet.h"
#include <cmdparser.hpp>

#include "version.h"

#include "NativeApps/Menu/AppSelector.h"

#ifdef WIN32
#include <windows.h>
#endif // WIN32

#ifdef ANDROID
#include "Android.h"
#include <spdlog/sinks/android_sink.h>
#endif


sf::Clock global_clock;

std::string error_message = "";
bool show_error = false;

int main(int argc, char** argv) {
    std::string app_path = "";
    bool path_is_local = false;

#ifdef WIN32
	SetConsoleOutputCP(CP_UTF8);
#endif

	Log::set_module("Main");
	spdlog::set_level(spdlog::level::debug);

#ifndef ANDROID
	cli::Parser parser(argc, argv);
	{
		parser.set_optional<std::string>("", "", "", "Path to vxp");
		parser.set_optional<bool>("l", "path_is_local", false, "Set to run from local filesystem");
#ifdef BUILTIN_GDB
		parser.set_optional<bool>("g", "gdb", false, "Set to run gdb server");
		parser.set_optional<int>("p", "gdb_port", 1234, "Port for gdb server");
#endif
	}
	parser.run_and_exit_if_error();
	app_path = parser.get<std::string>("");
	path_is_local = parser.get<bool>("l");

	if (app_path.size())
		spdlog::info("Vxp path from args: {} {}", app_path, path_is_local ? "(local path)" : "");

	fs::current_path(fs::path(argv[0]).parent_path());
#else
    auto android_logger = spdlog::android_logger_mt("android_logger", "MREmu");

    spdlog::set_default_logger(android_logger);
#endif

	spdlog::info("MREmu {}-{}", APP_VERSION_STR, APP_GIT_HASH);

    AppManager appManager;

#ifdef BUILTIN_GDB
	GDB::gdb_mode = parser.get<bool>("g");
	GDB::gdb_port = parser.get<int>("p");

	if(GDB::gdb_mode)
		GDB::wait();
#endif

	Memory::init(32 * 1024 * 1024);
	Cpu::init();
	Bridge::init();

	Network network;
	Graphic graphic;

	MREngine::SIM::init();
	MREngine::System::init();
	MREngine::CharSet::init();
	MREngine::AppAudio::init();

#ifdef ANDROID
	sf::RenderWindow win_device(sf::VideoMode::getDesktopMode(), "MREmu");
	win_device.setFramerateLimit(60);

	Android::wait_storage_permission(win_device);
#else // Not ANDROID

#ifdef DEBUG_WINDOW
	sf::RenderWindow win_debug(sf::VideoMode(1000, 600), std::string("MREmu Debug ") + APP_VERSION_STR + '-' + APP_GIT_HASH);
	win_debug.setFramerateLimit(60);
	ImGui::SFML::Init(win_debug);
#endif

	sf::RenderWindow win_device(sf::VideoMode(graphic.width, graphic.height + 208), "MREmu Device");
	win_device.setFramerateLimit(60);
#endif

	Path::init();

#ifdef BUILTIN_GDB
	if (GDB::gdb_mode)
		GDB::cpu_state = GDB::Stop;
#endif

	appManager.start();

	Device device(win_device);

	if (app_path.size()) {
		if (fs::exists(app_path) || path_is_local) {
			appManager.push_event(Event::launch{ Event::path_app{app_path, false} });
		}
		else {
			error_message = "VXP file does not exist:\n" + app_path;
			show_error = true;
		}
	}
	else
		NativeApps::Menu::AppSelector::start();
		
	sf::Clock fps;

	sf::Clock deltaClock;
	sf::Event event;

	while (win_device.isOpen()
#ifdef DEBUG_WINDOW
        && win_debug.isOpen()
#endif
    ) {
#ifdef DEBUG_WINDOW
		while (win_debug.pollEvent(event)) {
			ImGui::SFML::ProcessEvent(event);
			switch (event.type) {
			case sf::Event::Closed:
				win_debug.close();
				win_device.close();
				break;
			case sf::Event::Resized:
				win_debug.setView(sf::View(sf::FloatRect(0.f, 0.f, (float)event.size.width, (float)event.size.height)));
				break;
			}
		}
#endif
		device.process_events();
		
#ifdef DEBUG_WINDOW
		ImGui::SFML::Update(win_debug, deltaClock.restart());

		if (show_error) {
			ImGui::OpenPopup("VXP Error");
			show_error = false; // Only call OpenPopup once
		}
		if (ImGui::BeginPopupModal("VXP Error", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
			ImGui::Text("%s", error_message.c_str());
			if (ImGui::Button("OK", ImVec2(120, 0))) {
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}
#endif

		graphic.update_screen();

		device.draw();

#ifdef DEBUG_WINDOW
		if (ImGui::Begin("Fps")) {
			ImGui::Text("%1.3f", 1.f / fps.restart().asSeconds());
		}
		ImGui::End();

		Cpu::imgui_REG();

		device.imgui();
		graphic.imgui_screen();

		{
			auto lock = appManager.get_foreground_app_guard();
			App* foreground_app = appManager.get_foreground_app();
			if (foreground_app) {
				foreground_app->graphic.imgui_layers();
				foreground_app->graphic.imgui_canvases();

				if (ImGui::Begin("Memory")) { // Todo, move to Memory.h
					float size = foreground_app->app_memory.get_memory_size();
					float free_size = foreground_app->app_memory.get_free_memory_size();
					float used_size = size - free_size;
					ImGui::Text("All:\n%1.0f bytes\n%1.1f kb\n %1.3f mb\n",
						size, size / 1024.f, size / 1024.f / 1024.f);
					ImGui::Text("Free:\n%1.0f bytes\n%1.1f kb\n %1.3f mb\n",
						free_size, free_size / 1024.f, free_size / 1024.f / 1024.f);
					ImGui::Text("Used:\n%1.0f bytes\n%1.1f kb\n %1.3f mb\n",
						used_size, used_size / 1024.f, used_size / 1024.f / 1024.f);
					ImGui::Text("Used: %1.2f%%%", 100.f * used_size / size);
				}
				ImGui::End();
			}

			ImGui::SFML::Render(win_debug);
			win_debug.display();
			win_debug.clear();
		}
#endif

		win_device.display();
		win_device.clear(sf::Color::Black);
	}

	appManager.stop();

#ifdef DEBUG_WINDOW
	ImGui::SFML::Shutdown();
#endif
	return 0;
}