#pragma once
#include <vmbtcm.h>
#include <vmbtspp.h>
#include <cstdint>
#include <string>
#include <memory>
#include <AppContext.h>
#include <MREApi/Bluetooth.h>

class IBluetooth {
public:
	virtual void init();

	template<typename T>
	void push_event(int phandle, T ev) {
		AppContext::push_event(Event::bt_ev{ phandle, Event::btcm_ev{ ev } });
	}

	virtual vm_srv_bt_cm_power_status_enum get_power_status();

	virtual vm_srv_bt_cm_result_codes_enum set_power(bool on);

	virtual vm_srv_bt_cm_result_codes_enum set_visibility(vm_srv_bt_cm_visibility_type type);

	virtual vm_srv_bt_cm_visibility_type get_visibility();

	virtual int start_search(uint8_t max_response, uint16_t time_out, uint32_t cod, bool is_name_discovery);

	virtual vm_srv_bt_cm_result_codes_enum stop_search();

	virtual vm_srv_bt_cm_result_codes_enum set_host_name(const char* name);

	virtual vm_btcm_error_t get_host_dev_info(vm_srv_bt_cm_dev_struct* info);

	virtual int get_dev_num(vm_srv_bt_cm_dev_type_enum dev_type);

	virtual int get_dev_info_by_index(uint32_t idx, vm_srv_bt_cm_dev_type_enum dev_type, vm_srv_bt_cm_dev_struct* info);

	virtual int get_spp_minimal_buf();

	virtual std::shared_ptr<class IBluetoothSppService> get_spp_service();

	virtual ~IBluetooth() = default;
};

class IBluetoothSppService : public std::enable_shared_from_this<IBluetoothSppService> {
protected:
	VMUINT evt_mask = 0;
	void (*callback)(VMUINT evt, void* param, void* user_data) = nullptr;
	void* user_data = nullptr;
	
	int phandle = -1;

	std::u16string service_name = u"SPP";
	vm_srv_spp_security_level level;
public:
	int res_hd = -1;

	void push_event(VMUINT event, int ret, int conn_id = -1);

	void push_event(VMUINT event, int ret, std::shared_ptr<class IBluetoothSpp> conn);

	virtual int open(VMUINT evt_mask, void (*callback)(VMUINT evt, void* param, void* user_data), void* user_data);
	
	virtual int close();

	virtual int set_security_level(vm_srv_spp_security_level level);

	virtual int set_service_name(VMWCHAR* name);

	virtual int bind(uint16_t uuid);

	virtual int connect(
		const vm_srv_bt_cm_bt_addr* bt_addr,
		void* buf, uint32_t tx_size, uint32_t rx_size,
		uint16_t uuid);

	virtual int connect_ex(
		const vm_srv_bt_cm_bt_addr* bt_addr,
		void* buf, uint32_t tx_size, uint32_t rx_size,
		vm_srv_spp_connect_type conn_type,
		uint16_t uuid);

	virtual ~IBluetoothSppService() = default;
};

class IBluetoothSpp : public std::enable_shared_from_this<IBluetoothSpp> {
protected:
	std::weak_ptr<IBluetoothSppService> serv;
public:
	int conn_id = -1;

	IBluetoothSpp() = default;

	IBluetoothSpp(std::weak_ptr<IBluetoothSppService> serv);

	void push_event(VMUINT event, int ret);

	virtual int disconnect();

	virtual int write(const void* buf, uint32_t size);

	virtual int read(void* buf, uint32_t size);

	virtual int get_dev_addr(vm_srv_bt_cm_bt_addr* bt_addr);
	
	virtual int on_connect_ev();

	virtual int accept(void* buf, uint32_t tx_size, uint32_t rx_size);

	virtual int reject();

	virtual ~IBluetoothSpp() = default;
};

namespace Bluetooth {
	void set(std::shared_ptr<IBluetooth> prt);

	std::shared_ptr<IBluetooth> get();
}