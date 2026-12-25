#include <Bluetooth.h>
#include <AppContext.h>
#include <MreApi/Bluetooth.h>

namespace Bluetooth {
	bool inited = false;
	std::shared_ptr<IBluetooth> bt = std::make_shared<IBluetooth>();

	void set(std::shared_ptr<IBluetooth> prt) {
		if (!inited && prt)
			bt = prt;
	}

	std::shared_ptr<IBluetooth> get() {
		if (!inited) {
			inited = true;
			bt->init();
		}

		return bt;
	}
}

void IBluetooth::init() {}

vm_srv_bt_cm_power_status_enum IBluetooth::get_power_status() {
	return VM_SRV_BT_CM_POWER_OFF;
}

vm_srv_bt_cm_result_codes_enum IBluetooth::set_power(bool on) {
	return VM_SRV_BT_CM_RESULT_FAILED;
}

vm_srv_bt_cm_result_codes_enum IBluetooth::set_visibility(vm_srv_bt_cm_visibility_type type) {
	return VM_SRV_BT_CM_RESULT_FAILED;
}

vm_srv_bt_cm_visibility_type IBluetooth::get_visibility() {
	return VM_SRV_BT_CM_VISIBILITY_OFF;
}

int IBluetooth::start_search(uint8_t max_response, uint16_t time_out, uint32_t cod, bool is_name_discovery) {
	return VM_SRV_BT_CM_RESULT_FAILED;
}

vm_srv_bt_cm_result_codes_enum IBluetooth::stop_search() {
	return VM_SRV_BT_CM_RESULT_FAILED;
}

vm_srv_bt_cm_result_codes_enum IBluetooth::set_host_name(const char* name) {
	return VM_SRV_BT_CM_RESULT_FAILED;
}

vm_btcm_error_t IBluetooth::get_host_dev_info(vm_srv_bt_cm_dev_struct* info) {
	return VM_BT_CM_ERR_NOT_SUPPORT;
}

int IBluetooth::get_dev_num(vm_srv_bt_cm_dev_type_enum dev_type) {
	return 0;
}

int IBluetooth::get_dev_info_by_index(uint32_t idx, vm_srv_bt_cm_dev_type_enum dev_type, vm_srv_bt_cm_dev_struct* info) {
	return VM_BT_CM_ERR_NOT_SUPPORT;
}

int IBluetooth::get_spp_minimal_buf() {
	return 1024;
}

std::shared_ptr<IBluetoothSppService> IBluetooth::get_spp_service() {
	return nullptr;
}

// IBluetoothSppService

void IBluetoothSppService::push_event(VMUINT event, int ret, int conn_id) {
	AppContext::push_event(Event::bt_ev{ phandle, Event::btspp_ev{event, callback, user_data, res_hd, ret, conn_id} });
}

void IBluetoothSppService::push_event(VMUINT event, int ret, std::shared_ptr<IBluetoothSpp> conn) {
	AppContext::push_event(Event::bt_ev{ phandle, Event::btspp_ev{event, callback, user_data, res_hd, ret, conn} });
}

int IBluetoothSppService::open(VMUINT evt_mask, void (*callback)(VMUINT evt, void* param, void* user_data), void* user_data) {
	this->evt_mask = evt_mask;
	this->callback = callback;
	this->user_data = user_data;

	this->phandle = AppContext::get_executing_app_phandle();
	return VM_BT_SPP_ERR_SUCCESS;
}

int IBluetoothSppService::close() {
	return -1;
}

int IBluetoothSppService::set_security_level(vm_srv_spp_security_level level) {
	this->level = level;
	return VM_BT_SPP_ERR_SUCCESS;
}

int IBluetoothSppService::set_service_name(VMWCHAR* name) {
	if (!name)
		return VM_BT_SPP_ERR_BAD_PARAM;

	service_name = (char16_t*)name;
	return VM_BT_SPP_ERR_SUCCESS;
}

int IBluetoothSppService::bind(uint16_t uuid) {
	return -1;
}

int IBluetoothSppService::connect(
	const vm_srv_bt_cm_bt_addr* bt_addr,
	void* buf, uint32_t tx_size, uint32_t rx_size,
	uint16_t uuid)
{
	return -1;
}

int IBluetoothSppService::connect_ex(
	const vm_srv_bt_cm_bt_addr* bt_addr,
	void* buf, uint32_t tx_size, uint32_t rx_size,
	vm_srv_spp_connect_type conn_type,
	uint16_t uuid)
{
	if (conn_type == VM_SRV_SPP_CONNECT_WITH_SCO)
		return VM_BT_SPP_ERR_NOT_SUPPORT;
	
	return connect(bt_addr, buf, tx_size, rx_size, uuid);
}

// IBluetoothSpp

void IBluetoothSpp::push_event(VMUINT event, int ret) {
	if (!serv.expired())
		serv.lock()->push_event(event, ret, conn_id);
}

IBluetoothSpp::IBluetoothSpp(std::weak_ptr<IBluetoothSppService> serv) {
	this->serv = this->serv;
}

int IBluetoothSpp::disconnect() {
	return -1;
}

int IBluetoothSpp::write(const void* buf, uint32_t size) {
	return -1;
}

int IBluetoothSpp::read(void* buf, uint32_t size) {
	return -1;
}

int IBluetoothSpp::get_dev_addr(vm_srv_bt_cm_bt_addr* bt_addr) {
	return -1;
}

int IBluetoothSpp::on_connect_ev() {
	return -1;
}

int IBluetoothSpp::accept(void* buf, uint32_t tx_size, uint32_t rx_size) {
	return -1;
}

int IBluetoothSpp::reject() {
	return -1;
}