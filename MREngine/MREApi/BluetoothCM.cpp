#include "Bluetooth.h"
#include "../Bluetooth.h"
#include "../AppContext.h"
#include <vmbtcm.h>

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
