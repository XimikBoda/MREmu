#include "Bluetooth.h"
#include "../Bluetooth.h"
#include "../AppContext.h"
#include "../App.h"
#include <vmbtcm.h>

template<typename T>
static T* malloc_t() {
	return (T*)Memory::shared_malloc(sizeof(T));
}

typedef struct { int res_hd; void* user_data; int v1; } btcm_struct_1int_host;
typedef struct { int res_hd; void* user_data; int v1; int v2; } btcm_struct_2int_host;

typedef struct { int res_hd; emuptr_t user_data; int v1; } btcm_struct_1int_emu;
typedef struct { int res_hd; emuptr_t user_data; int v1; int v2; } btcm_struct_2int_emu;

static void* alloc_1int_struct(int res_hd, void* user_data, bool is_native, int v1) {
	if (is_native) {
		auto* st = malloc_t<btcm_struct_1int_host>();
		*st = { res_hd, user_data, v1 };
		return st;
	}
	else {
		auto* st = malloc_t<btcm_struct_1int_emu>();
		*st = { res_hd, ADDRESS_TO_EMU(user_data), v1 };
		return st;
	}
}

static void* alloc_2int_struct(int res_hd, void* user_data, bool is_native, int v1, int v2) {
	if (is_native) {
		auto* st = malloc_t<btcm_struct_2int_host>();
		*st = { res_hd, user_data, v1, v2 };
		return st;
	}
	else {
		auto* st = malloc_t<btcm_struct_2int_emu>();
		*st = { res_hd, ADDRESS_TO_EMU(user_data), v1, v2 };
		return st;
	}
}

void MREApi::AppBT::proccess_cm_event(Event::btcm_ev ev) {
	VMUINT event = 0;
	auto* app = AppContext::get_executing_app();
	bool is_native = app->is_native();

	for (int i = 1; i <= btcms.size(); ++i)
		if (btcms.is_active(i) && btcms[i].callback) {
			auto& cm = btcms[i];
			void* param = nullptr;

			if (auto* val = std::get_if<Event::btcm_activate>(&ev.data)) {
				event = VM_SRV_BT_CM_EVENT_ACTIVATE;
				param = alloc_1int_struct(i, cm.user_data, is_native, val->result);
			}
			else if (auto* val = std::get_if<Event::btcm_deactivate>(&ev.data)) {
				event = VM_SRV_BT_CM_EVENT_DEACTIVATE;
				param = alloc_1int_struct(i, cm.user_data, is_native, val->result);
			}
			else if (auto* val = std::get_if<Event::btcm_inquiry_indication>(&ev.data)) {
				event = VM_SRV_BT_CM_EVENT_INQUIRY_IND;
				param = alloc_1int_struct(i, cm.user_data, is_native, val->discovered_dev_num);
			}
			else if (auto* val = std::get_if<Event::btcm_inquiry_complete>(&ev.data)) {
				event = VM_SRV_BT_CM_EVENT_INQUIRY_COMPLETE;
				param = alloc_2int_struct(i, cm.user_data, is_native, val->result, val->is_cancelled);
			}
			else if (auto* val = std::get_if<Event::btcm_set_visibility>(&ev.data)) {
				event = VM_SRV_BT_CM_EVENT_SET_VISIBILITY;
				param = alloc_2int_struct(i, cm.user_data, is_native, val->result, val->is_from_mmi);
			}
			else if (auto* val = std::get_if<Event::btcm_set_name>(&ev.data)) {
				event = VM_SRV_BT_CM_EVENT_SET_NAME;
				param = alloc_1int_struct(i, cm.user_data, is_native, val->result);
			}

			if (cm.callback && (cm.evt_mask & event))
				app->run<false>(cm.callback, event, param, cm.user_data);

			if (param)
				Memory::shared_free(param);
		}
}

VMINT vm_btcm_init(void (*callback)(VMUINT evt, void* param, void* user_data), VMUINT evt_mask, void* user_data) {
	return AppContext::get_executing_app_bt().btcms.push({ callback, evt_mask, user_data });
}

VMINT vm_btcm_exit(VMINT res_hd) {
	auto& bt = AppContext::get_executing_app_bt();

	if (bt.btcms.is_active(res_hd)) {
		bt.btcms.remove(res_hd);
		return VM_BT_CM_ERR_SUCCESS;
	}
	else
		return VM_BT_CM_ERR_BAD_PARAM;
}

VMINT vm_btcm_get_power_status(void) {
	return Bluetooth::get()->get_power_status();
}

VMINT vm_btcm_switch_on(void) {
	return Bluetooth::get()->set_power(true);
}

VMINT vm_btcm_switch_off(void) {
	return Bluetooth::get()->set_power(false);
}

VMINT vm_btcm_srv_set_visibility(vm_srv_bt_cm_visibility_type type) {
	return Bluetooth::get()->set_visibility(type);
}

VMINT vm_btcm_srv_get_visibility(void) {
	return Bluetooth::get()->get_visibility();
}

VMINT vm_btcm_search(VMUINT8 max_response, VMUINT16 time_out, VMUINT cod, VMBYTE is_name_discovery) {
	return Bluetooth::get()->start_search(max_response, time_out, cod, is_name_discovery);
}

VMINT vm_btcm_search_abort(void) {
	return Bluetooth::get()->stop_search();
}

VMINT vm_btcm_set_host_name(VMUINT8* name) {
	return Bluetooth::get()->set_host_name((char*)name);
}

VMINT vm_btcm_get_host_dev_info(vm_srv_bt_cm_dev_struct* info) {
	return Bluetooth::get()->get_host_dev_info(info);
}

VMINT vm_btcm_get_dev_num(vm_srv_bt_cm_dev_type_enum dev_type) {
	return Bluetooth::get()->get_dev_num(dev_type);
}

VMINT vm_btcm_get_dev_info_by_index(VMUINT idx, vm_srv_bt_cm_dev_type_enum dev_type, vm_srv_bt_cm_dev_struct* info) {
	return Bluetooth::get()->get_dev_info_by_index(idx, dev_type, info);
}
