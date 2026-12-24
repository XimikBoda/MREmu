#pragma once
#include <filesystem>
#include <string>

class App;
class AppManager;

namespace MREApi {
	class SystemCallbacks;
	class Resources;
	class Tags;
	class AppGraphic;
	class Timer;
	class AppIO;
	class AppBT;
	class AppSock;
	class AppAudio;
	class Sensor;
}

namespace Event {
	struct launch;
	struct network;
	struct input;
	struct system;
	struct file_selector;
	struct text_input;
	struct bt_ev;
}

namespace Memory {
	class MemoryManager;
}

namespace AppContext {
	AppManager* get_app_manager();

	App* get_foreground_app();
	App* get_executing_app();
	App* get_app_by_phandle(int phandle);

	std::u8string_view get_foreground_app_name();

	int							get_executing_app_phandle();
	Memory::MemoryManager&		get_executing_app_memory();
	MREApi::SystemCallbacks&	get_executing_app_system_callbacks();
	MREApi::Resources&			get_executing_app_resources();
	MREApi::AppGraphic&			get_executing_app_graphic();
	MREApi::Timer&				get_executing_app_timer();
	MREApi::AppIO&				get_executing_app_io();
	MREApi::AppBT&				get_executing_app_bt();
	MREApi::AppAudio&			get_executing_app_audio();
	MREApi::AppSock&			get_executing_app_sock();
	MREApi::Sensor&				get_executing_app_sensor();
	std::filesystem::path		get_executing_app_path();
	bool						is_executing_app_native();

	void close_executing_app(bool soft = false);
	void close_app_by_phandle(int phandle, bool soft = false, bool pop = false);

	MREApi::Tags* get_tags_by_mem_adr(size_t offset_mem);

	void push_event(const Event::launch& ev, bool immediately = false);
	void push_event(const Event::network& ev);
	void push_event(const Event::input& ev);
	void push_event(const Event::system& ev);
	void push_event(const Event::file_selector& ev);
	void push_event(const Event::text_input& ev);
	void push_event(const Event::bt_ev& ev);

	void flush_screen();
};