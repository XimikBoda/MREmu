#include "ProgramManager.h"
#include "System.h"
#include "CharSet.h"
#include "../Memory.h"
#include "../AppManagerEvents.h"
#include "../AppContext.h"
#include "../App.h"
#include "../AppManager.h"
#include "../Path.h"
#include <vmcert.h>
#include <vmpromng.h>
#include <cstring>

static App* find_app(VM_P_HANDLE handle) {
	return handle == VM_PMNG_CUR_HANDLE ? AppContext::get_executing_app()
		: AppContext::get_app_by_phandle(handle);
}

VM_PROCESS_STATUS vm_pmng_state(VM_P_HANDLE p_handle) {
	App* app = find_app(p_handle);
	if (!app)
		return VM_PMNG_UNLOAD;
	if (app->state != App::Runned)
		return VM_PMNG_CLOSING;
	return app == AppContext::get_foreground_app() ? VM_PMNG_FOREGROUND : VM_PMNG_INACTIVE;
}

VM_P_HANDLE vm_pmng_get_handle(VMWSTR file_name) {
	if (!file_name)
		return 0;

	return AppContext::get_app_manager()->get_phandle_by_real_path(Path::path_from_emu(file_name));
}

VMINT vm_pmng_get_process_property(VM_P_HANDLE handle, vm_process_property* property) {
	if (!property)
		return VM_PMNG_ERROR_PARAM;

	App* app = find_app(handle);
	if (!app)
		return VM_PMNG_PROCESS_NO_EXISTS;

	memset(property, 0, sizeof(*property));
	property->pHandle = app->phandle;
	property->appID = app->tags.read_uint32(VM_CE_INFO_APP_ID);
	property->status = vm_pmng_state(app->phandle);
	property->pParentHandle = app->parent_phandle;
	utf8_to_ucs2(app->path.u8string(), property->filePath, VM_MAX_PATH);
	return VM_PMNG_OP_OK;
}

VM_P_HANDLE vm_pmng_get_current_handle(void) {
	return AppContext::get_executing_app_phandle();;
}

void vm_reg_msg_proc(VM_MESSAGE_PROC proc) {
	MREApi::SystemCallbacks& sc = AppContext::get_executing_app_system_callbacks();
	sc.msg_proc = proc;
	//TODO
}

VMINT vm_post_msg(VM_P_HANDLE phandle, VMUINT msg_id, VMINT wparam, VMINT lparam) {
	AppContext::push_event(Event::system{ phandle, Event::message{ 
		vm_pmng_get_current_handle(), msg_id, wparam, lparam }});
	return 1; //TODO
}

VMINT vm_send_msg(VM_P_HANDLE phandle, VMUINT msg_id, VMINT wparam, VMINT lparam) {
	return AppContext::get_app_manager()->send_message(phandle, Event::message{
		vm_pmng_get_current_handle(), msg_id, wparam, lparam });
}

void vm_start_app(const VMWCHAR* filepath, VMINT parent_app_handle, VMINT is_parent_exit) {
	auto u8str = ucs2_to_utf8((VMWSTR)filepath);

	AppContext::push_event(Event::launch{ Event::path_app{u8str, true}, parent_app_handle, (bool)is_parent_exit });
}

void vm_start_app_with_para(const VMWCHAR* filepath, VMINT parent_app_handle, VMINT is_parent_exit, void* parameter, VMINT parameter_size) {
	//TODO
}

void vm_exit_app(void) {
	AppContext::close_executing_app();
}