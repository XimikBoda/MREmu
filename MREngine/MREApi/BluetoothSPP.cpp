#include "Bluetooth.h"
#include "../Bluetooth.h"
#include "../AppContext.h"
#include "../App.h"
#include <vmbtspp.h>

void MREApi::AppBT::proccess_spp_event(Event::btspp_ev ev) {
	int conn_id = -1;

	if (auto* val = std::get_if<int>(&ev.conn))
		conn_id = *val;
	else if (auto* val = std::get_if<std::shared_ptr<IBluetoothSpp>>(&ev.conn)) {
		conn_id = btspps.push(*val);
		(*val)->conn_id = conn_id;

		if (ev.event == VM_SRV_SPP_EVENT_CONNECT)
			(*val)->on_connect_ev();
	}

	vm_srv_spp_event_cntx param = {ev.res_hd, ev.user_data, ev.ret, conn_id};
	auto* app = AppContext::get_executing_app();

	if (ev.callback)
		app->run<false>(ev.callback, ev.event, SppEventBridge(&param, app->is_native()).get(), ev.user_data);
}

VMINT vm_btspp_get_min_buf_size(void) {
	return Bluetooth::get()->get_spp_minimal_buf();
}

VMINT vm_btspp_open(VMUINT evt_mask, void (*callback)(VMUINT evt, void* param, void* user_data), void* user_data) {
	if (!callback)
		return VM_BT_SPP_ERR_BAD_PARAM;
	
	auto spp_serv = Bluetooth::get()->get_spp_service();

	if (!spp_serv)
		return VM_BT_SPP_ERR_BAD_PARAM;

	auto& bt = AppContext::get_executing_app_bt();

	int h = bt.btspp_servs.push(spp_serv);
	spp_serv->res_hd = h;

	int res = spp_serv->open(evt_mask, callback, user_data);
	if (res < 0) {
		bt.btspp_servs.remove(h);
		return res;
	}

	return h;
}

VMINT vm_btspp_close(VMINT res_hd) {
	auto& bt = AppContext::get_executing_app_bt();

	if (bt.btspp_servs.is_active(res_hd)) {
		bt.btspp_servs[res_hd]->close();
		bt.btspp_servs[res_hd].reset();
		bt.btspp_servs.remove(res_hd);
		return VM_BT_SPP_ERR_SUCCESS;
	}
	else
		return VM_BT_SPP_ERR_BAD_PARAM;
}

VMINT vm_btspp_set_security_level(VMINT res_hd, VMINT level) {
	auto& bt = AppContext::get_executing_app_bt();

	if (!bt.btspp_servs.is_active(res_hd))
		return VM_BT_SPP_ERR_BAD_PARAM;

	return bt.btspp_servs[res_hd]->set_security_level((vm_srv_spp_security_level)level);
}

VMINT vm_btspp_set_service_name(VMINT res_hd, VMWCHAR* name) {
	auto& bt = AppContext::get_executing_app_bt();

	if (!bt.btspp_servs.is_active(res_hd))
		return VM_BT_SPP_ERR_BAD_PARAM;

	return bt.btspp_servs[res_hd]->set_service_name(name);
}

VMINT vm_btspp_bind(VMINT res_hd, VMUINT16 uuid) {
	auto& bt = AppContext::get_executing_app_bt();

	if (!bt.btspp_servs.is_active(res_hd))
		return VM_BT_SPP_ERR_BAD_PARAM;

	return bt.btspp_servs[res_hd]->bind(uuid);
}

VMINT vm_btspp_connect(VMINT res_hd,
	const vm_srv_bt_cm_bt_addr* bt_addr,
	void* buf, VMUINT tx_size, VMUINT rx_size,
	VMUINT16 uuid) 
{
	auto& bt = AppContext::get_executing_app_bt();

	if (!bt.btspp_servs.is_active(res_hd))
		return VM_BT_SPP_ERR_BAD_PARAM;

	return bt.btspp_servs[res_hd]->connect(bt_addr, buf, tx_size, rx_size, uuid);
}

VMINT vm_btspp_connect_ex(VMINT res_hd,
	const vm_srv_bt_cm_bt_addr* bt_addr,
	void* buf, VMUINT tx_size, VMUINT rx_size,
	vm_srv_spp_connect_type conn_type,
	VMUINT16 uuid)
{
	auto& bt = AppContext::get_executing_app_bt();

	if (!bt.btspp_servs.is_active(res_hd))
		return VM_BT_SPP_ERR_BAD_PARAM;

	return bt.btspp_servs[res_hd]->connect_ex(bt_addr, buf, tx_size, rx_size, conn_type, uuid);
}

VMINT vm_btspp_disconnect(VMINT conn_id) {
	auto& bt = AppContext::get_executing_app_bt();

	if (!bt.btspps.is_active(conn_id))
		return VM_BT_SPP_ERR_BAD_PARAM;

	int res = bt.btspps[conn_id]->disconnect();

	bt.btspps[conn_id].reset();
	bt.btspps.remove(conn_id);
	return res;
}

VMINT vm_btspp_write(VMUINT conn_id, void* buf, VMUINT size) {
	auto& bt = AppContext::get_executing_app_bt();

	if (!bt.btspps.is_active(conn_id))
		return VM_BT_SPP_ERR_BAD_PARAM;

	return bt.btspps[conn_id]->write(buf, size);
}

VMINT vm_btspp_read(VMUINT conn_id, void* buf, VMUINT size) {
	auto& bt = AppContext::get_executing_app_bt();

	if (!bt.btspps.is_active(conn_id))
		return VM_BT_SPP_ERR_BAD_PARAM;

	return bt.btspps[conn_id]->read(buf, size);
}

VMINT vm_btspp_get_dev_addr(VMINT conn_id, vm_srv_bt_cm_bt_addr* bt_addr) {
	auto& bt = AppContext::get_executing_app_bt();

	if (!bt.btspps.is_active(conn_id))
		return VM_BT_SPP_ERR_BAD_PARAM;

	return bt.btspps[conn_id]->get_dev_addr(bt_addr);
}

VMINT vm_btspp_accept(VMINT conn_id, void* buf, VMUINT tx_size, VMUINT rx_size) {
	auto& bt = AppContext::get_executing_app_bt();

	if (!bt.btspps.is_active(conn_id))
		return VM_BT_SPP_ERR_BAD_PARAM;

	return bt.btspps[conn_id]->accept(buf, tx_size, rx_size);
}

VMINT vm_btspp_reject(VMINT conn_id) {
	auto& bt = AppContext::get_executing_app_bt();

	if (!bt.btspps.is_active(conn_id))
		return VM_BT_SPP_ERR_BAD_PARAM;

	int res = bt.btspps[conn_id]->reject();
	
	bt.btspps[conn_id].reset();
	bt.btspps.remove(conn_id);
	return res;
}

