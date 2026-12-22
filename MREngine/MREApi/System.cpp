#include "System.h"
#include "IO.h"
#include "CharSet.h"
#include "../Memory.h"
#include "../Log.h"
#include "../AppContext.h"
#include <vmsys.h>
#include <vmtel.h>
#include <vmio.h>
#include <vmmissing.h>
#include <string>
#include <cstring>
#include <filesystem>
#include <SFML/System/Clock.hpp>

namespace fs = std::filesystem;

void MREApi::System::init(){}

static std::time_t get_tz_offset_seconds() {
#ifndef WIN32
	std::time_t t = std::time(nullptr);
	std::tm lt = {};
	localtime_r(&t, &lt);
	return lt.tm_gmtoff;
#else
	auto now = std::chrono::system_clock::now();
	auto info = std::chrono::current_zone()->get_info(now);
	return info.offset.count();
#endif
}

//MRE API

VMINT vm_get_time(vm_time_t* time) {
	if (!time)
		return -1;

	std::time_t t = std::time(nullptr);
	std::tm* const pTInfo = std::localtime(&t);
	time->year = 1900 + pTInfo->tm_year;
	time->mon = pTInfo->tm_mon + 1;
	time->day = pTInfo->tm_mday;
	time->hour = pTInfo->tm_hour;
	time->min = pTInfo->tm_min;
	time->sec = pTInfo->tm_sec;
	return 0;
}

VMINT vm_get_curr_utc(VMUINT* utc) {
	if (!utc)
		return -1;
	*utc = (VMUINT)(std::time(nullptr) + get_tz_offset_seconds());
	return 0;
}

VMINT vm_get_utc(VMUINT* utc) {
	if (!utc)
		return -1;
	*utc = (VMUINT)std::time(nullptr);
	return 0;
}

float vm_get_sys_time_zone(void) {
	return (float)(get_tz_offset_seconds()) / 3600.0f;
}

VMINT vm_get_sys_scene(void) {
	return 0; // standard mode
}

malloc_stat_t* vm_get_malloc_stat(void) {
	Memory::MemoryManager& mm = AppContext::get_executing_app_memory();
	
	return mm.get_stat_prt();
}

void* vm_malloc(int size) {
	auto prt = Memory::app_malloc(size);
	if(!prt)
		spdlog::warn("vm_malloc({}) = 0", size);
	return prt;
}

void* vm_calloc(int size) {
	void* adr = vm_malloc(size);
	if (adr)
		memset(adr, 0, size);
	else
		spdlog::warn("vm_calloc({}) = 0", size);
	return adr;
}

void* vm_realloc(void* p, int size) {
	auto prt = Memory::app_realloc(p, size);
	if (!prt)
		spdlog::warn("vm_realloc({}, {}) = 0", p, size);
	return prt;
}

void vm_free(void* ptr) {
	Memory::app_free(ptr);
}

void* vm_global_malloc(unsigned int size) {
	auto prt = Memory::shared_malloc(size);
	if (!prt)
		spdlog::warn("vm_global_malloc({}) = 0", size);
	return prt;
}

void vm_global_free(void* ptr) {
	Memory::shared_free(ptr); // TODO, need to be careful, posible to free system mem
}

VMINT vm_global_get_max_alloc_size(void) {
	return 8 * 1024 * 1024; //TODO
}

void vm_reg_sysevt_callback(void (*f)(VMINT message, VMINT param)) {
	MREApi::SystemCallbacks& sc = AppContext::get_executing_app_system_callbacks();
	sc.sysevt = f;
}


VMUINT vm_get_mre_total_mem_size(void) {
	return shared_memory_size;
}

VMINT vm_get_tick_count(void) {
	extern sf::Clock global_clock;
	return global_clock.getElapsedTime().asMilliseconds();
}

VMINT vm_get_exec_filename(VMWSTR filename) {//TODO
	fs::path path = AppContext::get_executing_app_path();
	utf8_to_ucs2(path.u8string(), filename, 260);
	return 0;
}

VMUINT vm_get_sys_property(const VMINT key, VMCHAR* value, VMUINT len) { // TODO
	const char* str = "";
	switch (key) {
	case MRE_SYS_EQUIPMENT_ID:
		str = "MREmu";
		break;
	case MRE_SYS_HOST_MAX_MEM:
	{
		static std::string mem = std::to_string(vm_get_mre_total_mem_size() / 1024);
		str = mem.c_str();
		break;
	}
	}
	if (value) {
		size_t len_to_cpy = std::min<size_t>(strlen(str), len);
		memcpy(value, str, len_to_cpy + (len_to_cpy < len ? 1 : 0));
		return len_to_cpy;
	}
	return 0;
}

VMINT vm_switch_power_saving_mode(power_saving_mode_enum mode){
	return 0;
}

VMBOOL vm_appmgr_is_installed(VMWSTR path, vm_install_id install_id) {
	return 0;
}

VMINT vm_appmgr_get_installed_list(VMINT flag, vm_install_id* install_id_list, VMUINT* num) {
	*num = 0;
	return 0; // tmp
}

VMINT vm_open_wap_url(VMWSTR url) {
	auto u8str = ucs2_to_utf8(url);
	spdlog::info("vm_open_wap_url(\"{}\")", (const char*)u8str.c_str());
	return 0;
}

VMINT vm_get_sysconf(char* data) {
	if (!data)
		return 0;

	int f = vm_file_open((VMWSTR)u"d:\\sysconf.dat", MODE_READ, 1);
	if (f < 0) {
		memset(data, 0, VM_SYSCONF_SIZE);
		return 1;
	}

	VMUINT nread = 0;
	vm_file_read(f, data, VM_SYSCONF_SIZE, &nread);
	vm_file_close(f);

	if (nread != VM_SYSCONF_SIZE)
		memset(data, 0, VM_SYSCONF_SIZE);

	return 1;
}

VMINT vm_set_sysconf(char* data) {
	if (!data)
		return 0;

	int f = vm_file_open((VMWSTR)u"d:\\sysconf.dat", MODE_CREATE_ALWAYS_WRITE, 1);
	if (f < 0)
		return 0;

	VMUINT nwrite = 0;
	vm_file_write(f, data, VM_SYSCONF_SIZE, &nwrite);
	vm_file_close(f);

	return nwrite == VM_SYSCONF_SIZE;
}

VMINT vm_get_app_state_list(char* data) {
	if (!data)
		return 0;

	int f = vm_file_open((VMWSTR)u"d:\\app_state.dat", MODE_READ, 1);
	if (f < 0) {
		memset(data, 0, VM_APP_STATE_SIZE);
		return 1;
	}

	VMUINT nread = 0;
	vm_file_read(f, data, VM_APP_STATE_SIZE, &nread);
	vm_file_close(f);

	if (nread != VM_APP_STATE_SIZE)
		memset(data, 0, VM_APP_STATE_SIZE);

	return 1;
}

VMINT vm_set_app_state_list(char* data) {
	if (!data)
		return 0;

	int f = vm_file_open((VMWSTR)u"d:\\app_state.dat", MODE_CREATE_ALWAYS_WRITE, 1);
	if (f < 0) 
		return 0;

	VMUINT nwrite = 0;
	vm_file_write(f, data, VM_APP_STATE_SIZE, &nwrite);
	vm_file_close(f);

	return nwrite == VM_APP_STATE_SIZE;
}
