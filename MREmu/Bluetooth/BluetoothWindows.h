#include <Bluetooth.h>
#if defined(HOST_BT) && defined(WIN32)
#include "BluetoothSppSock.h"

#include <winrt/base.h>
#include <winsock2.h>
#include <ws2bth.h>

#include <atomic>
#include <thread>
#include <mutex>

class BluetoothWindows : public IBluetooth {
	bool visibility = false;

	std::atomic<bool> searching{ false };
	std::thread search_thread;
	std::mutex dev_mutex;
	std::vector<vm_srv_bt_cm_dev_struct> discovered_devs;
	std::vector<vm_srv_bt_cm_dev_struct> cached_devs;
public:

	vm_srv_bt_cm_power_status_enum get_power_status() override;

	winrt::fire_and_forget set_power_async(bool on);
	vm_srv_bt_cm_result_codes_enum set_power(bool on) override;

	vm_srv_bt_cm_result_codes_enum set_visibility(vm_srv_bt_cm_visibility_type type) override;

	vm_srv_bt_cm_visibility_type get_visibility() override;

	int start_search(uint8_t max_response, uint16_t time_out, uint32_t cod, bool is_name_discovery) override;

	vm_srv_bt_cm_result_codes_enum stop_search() override;

	vm_srv_bt_cm_result_codes_enum set_host_name(const char* name) override;

	vm_btcm_error_t get_host_dev_info(vm_srv_bt_cm_dev_struct* info) override;

	void refresh_cached_devs(vm_srv_bt_cm_dev_type_enum dev_type);

	int get_dev_num(vm_srv_bt_cm_dev_type_enum dev_type) override;

	VMINT get_dev_info_by_index(VMUINT idx, vm_srv_bt_cm_dev_type_enum dev_type, vm_srv_bt_cm_dev_struct* info) override;

	std::shared_ptr<class IBluetoothSppService> get_spp_service();

	~BluetoothWindows();
};

class BluetoothSppServiceWindows : public IBluetoothSppService {
	SOCKET listen_sock = INVALID_SOCKET;
	SOCKADDR_BTH local_addr = {};
	GUID service_guid = {};

	CSADDR_INFO cs_addr = {};
	WSAQUERYSETW qs = {};

	bool sdp_registered;
	std::atomic<bool> running{ false };
	std::thread accept_thread;
public:
	int close() override;

	int bind(uint16_t uuid) override;

	int connect(
		const vm_srv_bt_cm_bt_addr* bt_addr,
		void* buf, uint32_t tx_size, uint32_t rx_size,
		uint16_t uuid) override;

	virtual ~BluetoothSppServiceWindows();
};

#endif // HOST_BT && WIN32