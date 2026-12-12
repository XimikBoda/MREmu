#include <iostream>
#include <thread>

#ifdef DEBUG_WINDOW
#include "imgui.h"
#include "imgui-SFML.h"
#endif

#include <SFML/Window.hpp>
#include <SFML/Graphics.hpp>
#include <cmdparser.hpp>

#include "MREngine.h"
#include "Log.h"
#include "Path.h"
#include "Icon.h"

#include "Device/Device.h"

#include "version.h"

#include "NativeApps/Menu/AppSelector.h"

#ifdef WIN32
#include <windows.h>
#endif // WIN32

#ifdef ANDROID
#include "Android.h"
#include <spdlog/sinks/android_sink.h>
#endif

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>

struct WinUtf8Args {
	std::vector<std::string> storage;
	std::vector<char*> argv;
	int argc = 0;

	WinUtf8Args() {
		LPWSTR* wargv = CommandLineToArgvW(GetCommandLineW(), &argc);
		if (!wargv) return;

		storage.reserve(argc);
		argv.reserve(argc + 1);

		for (int i = 0; i < argc; ++i) {
			int len = WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, nullptr, 0, nullptr, nullptr);
			std::string utf8(len > 0 ? len - 1 : 0, '\0');
			if (len > 0) {
				WideCharToMultiByte(CP_UTF8, 0, wargv[i], -1, &utf8[0], len, nullptr, nullptr);
			}
			storage.push_back(std::move(utf8));
			argv.push_back(storage.back().data());
		}
		argv.push_back(nullptr);
		LocalFree(wargv);
	}
};
#endif

int main(int argc, char** argv) {
    fs::path app_path;
    bool path_is_local = false;

#ifdef WIN32
	SetConsoleOutputCP(CP_UTF8);

	WinUtf8Args win_args;
	if (win_args.argc > 0) {
		argc = win_args.argc;
		argv = win_args.argv.data();
	}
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
	app_path = (const char8_t*)parser.get<std::string>("").c_str();
	path_is_local = parser.get<bool>("l");

	if (app_path.u8string().length())
		spdlog::info("Vxp path from args: {} {}", (const char*)app_path.u8string().c_str(), path_is_local ? "(local path)" : "");

	fs::current_path(fs::path(argv[0]).parent_path());
#else
    auto android_logger = spdlog::android_logger_mt("android_logger", "MREmu");

    spdlog::set_default_logger(android_logger);
#endif

	spdlog::info("MREmu {}-{}", APP_VERSION_STR, APP_GIT_HASH);


#ifdef BUILTIN_GDB
	GDB::gdb_mode = parser.get<bool>("g");
	GDB::gdb_port = parser.get<int>("p");

	if(GDB::gdb_mode)
		GDB::wait();
#endif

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

	sf::RenderWindow win_device(sf::VideoMode(240, 320 + 208), "MREmu Device");
	win_device.setFramerateLimit(60);

	{
		sf::Image im;
		im.loadFromMemory(MREmu_16x16_alt_png, MREmu_16x16_alt_png_len);
		win_device.setIcon(im.getSize().x, im.getSize().y, im.getPixelsPtr());
#ifdef DEBUG_WINDOW
		win_debug.setIcon(im.getSize().x, im.getSize().y, im.getPixelsPtr());
#endif
	}

#endif

	Path::init_directories();

	MREngine mrengine;

#ifdef BUILTIN_GDB
	if (GDB::gdb_mode)
		GDB::cpu_state = GDB::Stop;
#endif

	mrengine.appManager.start();

	Device device(win_device);

	if (app_path.u8string().size()) {
		if (fs::exists(app_path) || path_is_local) {
			mrengine.appManager.push_event(Event::launch{ Event::path_app{app_path, path_is_local} });
		}
		else {
			//error_message = "VXP file does not exist:\n" + app_path;
			//show_error = true;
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

		//if (show_error) {
		//	ImGui::OpenPopup("VXP Error");
		//	show_error = false; // Only call OpenPopup once
		//}
		//if (ImGui::BeginPopupModal("VXP Error", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
		//	ImGui::Text("%s", error_message.c_str());
		//	if (ImGui::Button("OK", ImVec2(120, 0))) {
		//		ImGui::CloseCurrentPopup();
		//	}
		//	ImGui::EndPopup();
		//}
#endif

		mrengine.graphic.update_screen();

		device.draw();

#ifdef DEBUG_WINDOW
		if (ImGui::Begin("Fps")) {
			ImGui::Text("%1.3f", 1.f / fps.restart().asSeconds());
		}
		ImGui::End();

		Cpu::imgui_REG();

		device.imgui();
		mrengine.graphic.imgui_screen();

		{
			auto lock = mrengine.appManager.get_foreground_app_guard();
			App* foreground_app = mrengine.appManager.get_foreground_app();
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

	mrengine.appManager.stop();

#ifdef DEBUG_WINDOW
	ImGui::SFML::Shutdown();
#endif
	return 0;
}