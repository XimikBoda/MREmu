#include "BluetoothWindows.h"
#if defined(HOST_BT) && defined(WIN32)
#include <windows.h>
#include <bluetoothapis.h>
#include <ws2def.h>
#include <ws2bth.h>
#include <codecvt>
#include <set>

#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Devices.Bluetooth.h>
#include <winrt/Windows.Devices.Radios.h>
#include <winrt/Windows.System.h>

#include <Log.h>
#include <MREApi/CharSet.h>
#include <unordered_set>

using namespace winrt;
using namespace Windows::Devices::Bluetooth;
using namespace Windows::Devices::Radios;

vm_srv_bt_cm_power_status_enum BluetoothWindows::get_power_status() {
	BLUETOOTH_FIND_RADIO_PARAMS params = { sizeof(BLUETOOTH_FIND_RADIO_PARAMS) };
	HANDLE hRadio = nullptr;

	HBLUETOOTH_RADIO_FIND hFind = BluetoothFindFirstRadio(&params, &hRadio);
	if (!hFind)
		return VM_SRV_BT_CM_POWER_OFF;

	BLUETOOTH_RADIO_INFO radioInfo = { sizeof(BLUETOOTH_RADIO_INFO) };
	bool is_on = (BluetoothGetRadioInfo(hRadio, &radioInfo) == ERROR_SUCCESS);

	CloseHandle(hRadio);
	BluetoothFindRadioClose(hFind);

	return is_on ? VM_SRV_BT_CM_POWER_ON : VM_SRV_BT_CM_POWER_OFF;
}

winrt::fire_and_forget BluetoothWindows::set_power_async(bool on) {
	co_await winrt::resume_background();

	bool ok = false;
	try {
		BluetoothAdapter adapter = co_await BluetoothAdapter::GetDefaultAsync();
		if (adapter) {
			Radio radio = co_await adapter.GetRadioAsync();
			if (radio) {
				auto access = co_await radio.SetStateAsync(on ? RadioState::On : RadioState::Off);
				ok = (access == RadioAccessStatus::Allowed);
			}
		}
	}
	catch (winrt::hresult_error const& e) {
		spdlog::error("Can`t init Bluetooth: {}", winrt::to_string(e.message()));
	}

	//TODO add event
}

vm_srv_bt_cm_result_codes_enum BluetoothWindows::set_power(bool on) {
	set_power_async(on);

	return VM_SRV_BT_CM_RESULT_SUCCESS;
}

vm_srv_bt_cm_result_codes_enum BluetoothWindows::set_visibility(vm_srv_bt_cm_visibility_type type) {
	visibility = type != VM_SRV_BT_CM_VISIBILITY_OFF;
	return VM_SRV_BT_CM_RESULT_SUCCESS;
}

vm_srv_bt_cm_visibility_type BluetoothWindows::get_visibility() {
	return visibility ? VM_SRV_BT_CM_VISIBILITY_ON : VM_SRV_BT_CM_VISIBILITY_OFF;
}

static void bt_mac_conv_to_mre(uint8_t* out, uint8_t* in) {
	out[0] = in[0], out[1] = in[1], out[2] = in[2], out[3] = 0x00;
	out[4] = in[3], out[5] = 0x0F; // 5th byte is supposedly an alignment byte.
	out[6] = in[4], out[7] = in[5];
}

static void bt_mac_conv_from_mre(uint8_t* out, uint8_t* in) {
	out[0] = in[0], out[1] = in[1], out[2] = in[2];
	out[3] = in[4], out[4] = in[6], out[5] = in[7];
}

static vm_srv_bt_cm_dev_struct radio_info_to_mre(BLUETOOTH_RADIO_INFO &info) {
	vm_srv_bt_cm_dev_struct dev = {};

	auto name = utf8_to_ascii(ucs2_to_utf8((VMWSTR)info.szName));
	if (name.size() >= VM_SRV_BT_CM_BD_FNAME_LEN - 1)
		name.resize(VM_SRV_BT_CM_BD_FNAME_LEN - 1);

	dev.cod = (VMUINT)info.ulClassofDevice;
	memcpy(dev.name, name.c_str(), name.size() + 1);
	bt_mac_conv_to_mre((uint8_t*)&dev.bd_addr, (uint8_t*)info.address.rgBytes);

	dev.attribute = 0;
	dev.service_list_num = 1;
	dev.service_list[0] = 0x1101;

	return dev;
}

static vm_srv_bt_cm_dev_struct dev_info_to_mre(BLUETOOTH_DEVICE_INFO& info) {
	vm_srv_bt_cm_dev_struct dev = {};

	auto name = utf8_to_ascii(ucs2_to_utf8((VMWSTR)info.szName));
	if (name.size() >= VM_SRV_BT_CM_BD_FNAME_LEN - 1)
		name.resize(VM_SRV_BT_CM_BD_FNAME_LEN - 1);

	dev.cod = (VMUINT)info.ulClassofDevice;
	memcpy(dev.name, name.c_str(), name.size() + 1);
	bt_mac_conv_to_mre((uint8_t*)&dev.bd_addr, (uint8_t*)info.Address.rgBytes);

	dev.attribute = 0;
	dev.service_list_num = 1;
	dev.service_list[0] = 0x1101;
	return dev;
}

static uint64_t filetime_to_u64(const FILETIME& ft) {
	return (uint64_t(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
}

static bool is_device_online(const BLUETOOTH_DEVICE_INFO& dev, uint64_t search_start_ft) {
	if (dev.fConnected)
		return true;

	FILETIME seen_ft = {};
	if (!SystemTimeToFileTime(&dev.stLastSeen, &seen_ft))
		return false;

	constexpr uint64_t margin = 5ULL * 10'000'000ULL;
	return filetime_to_u64(seen_ft) + margin >= search_start_ft;
}

int BluetoothWindows::start_search(uint8_t max_response, uint16_t time_out, uint32_t cod, bool is_name_discovery) {
	if (searching.exchange(true))
		return VM_SRV_BT_CM_RESULT_FAILED;

	if (search_thread.joinable())
		search_thread.join();

	{
		std::lock_guard<std::mutex> lock(dev_mutex);
		discovered_devs.clear();
	}

	int phandle = AppContext::get_executing_app_phandle();;

	search_thread = std::thread([this, max_response, time_out, phandle]() {
		using namespace std::chrono;

		const int total_sec = (time_out > 0) ? time_out : 15;
		const auto deadline = steady_clock::now() + seconds(total_sec);

		FILETIME start_ft = {};
		GetSystemTimeAsFileTime(&start_ft);
		const uint64_t search_start_u64 = filetime_to_u64(start_ft);

		std::unordered_set<BTH_ADDR> seen_addrs;
		uint32_t found_count = 0;

		auto run_pass = [&](bool issue_inquiry, UCHAR timeout_mult) -> bool {
			BLUETOOTH_DEVICE_SEARCH_PARAMS sp = {};
			sp.dwSize = sizeof(sp);
			sp.fReturnAuthenticated = TRUE;
			sp.fReturnRemembered = TRUE;
			sp.fReturnUnknown = TRUE;
			sp.fReturnConnected = TRUE;
			sp.fIssueInquiry = issue_inquiry ? TRUE : FALSE;
			sp.cTimeoutMultiplier = timeout_mult;
			sp.hRadio = NULL;

			BLUETOOTH_DEVICE_INFO dev_info = {};
			dev_info.dwSize = sizeof(dev_info);

			HBLUETOOTH_DEVICE_FIND hFind = BluetoothFindFirstDevice(&sp, &dev_info);
			if (!hFind)
				return false;

			do {
				if (!searching)
					break;

				BTH_ADDR raw_addr = dev_info.Address.ullLong;
				if (!seen_addrs.insert(raw_addr).second)
					continue;

				if (!is_device_online(dev_info, search_start_u64))
					continue;

				vm_srv_bt_cm_dev_struct mre_dev = dev_info_to_mre(dev_info);

				//if(strcmp((char*)mre_dev.name, "3GT_BLQ"))
				//	continue;

				{
					std::lock_guard<std::mutex> lock(dev_mutex);
					discovered_devs.push_back(mre_dev);
					found_count = (uint32_t)discovered_devs.size();
				}

				this->push_event(phandle, Event::btcm_inquiry_indication{ (int)found_count });

				if (max_response > 0 && found_count >= max_response)
					break;

			} while (searching && BluetoothFindNextDevice(hFind, &dev_info));

			BluetoothFindDeviceClose(hFind);
			return (max_response > 0 && found_count >= max_response);
			};

		bool limit_reached = false;//run_pass(false, 0);

		while (searching && !limit_reached && steady_clock::now() < deadline) {
			auto remaining = duration_cast<seconds>(deadline - steady_clock::now()).count();
			if (remaining <= 0)
				break;

			UCHAR chunk_mult = (remaining < 5) ? (UCHAR)std::clamp((int)(remaining / 1.28f + 0.5f), 1, 4) : 4;
			limit_reached = run_pass(true, chunk_mult);
		}

		bool was_cancelled = !searching.exchange(false);
		this->push_event(phandle, Event::btcm_inquiry_complete{ 1, was_cancelled });
		});

	return VM_SRV_BT_CM_RESULT_SUCCESS;
}

vm_srv_bt_cm_result_codes_enum BluetoothWindows::stop_search() {
	if (!searching)
		return VM_SRV_BT_CM_RESULT_SUCCESS;

	searching = false;
	return VM_SRV_BT_CM_RESULT_SUCCESS;
}

vm_srv_bt_cm_result_codes_enum BluetoothWindows::set_host_name(const char* name) {
	if(!name)
		return VM_SRV_BT_CM_RESULT_FAILED;

	spdlog::info("App try change Bluetooth name to {}", name);
	return VM_SRV_BT_CM_RESULT_SUCCESS;
}

vm_btcm_error_t BluetoothWindows::get_host_dev_info(vm_srv_bt_cm_dev_struct* vm_info) {
	if (!vm_info)
		return VM_BT_CM_ERR_BAD_PARAM;

	memset(vm_info, 0, sizeof(*vm_info));

	BLUETOOTH_FIND_RADIO_PARAMS params = { sizeof(BLUETOOTH_FIND_RADIO_PARAMS) };
	HANDLE hRadio = nullptr;
	HBLUETOOTH_RADIO_FIND hFind = BluetoothFindFirstRadio(&params, &hRadio);

	if (!hFind)
		return VM_BT_CM_ERR_NOT_SUPPORT;

	BLUETOOTH_RADIO_INFO info = { sizeof(BLUETOOTH_RADIO_INFO) };
	DWORD res = BluetoothGetRadioInfo(hRadio, &info);

	CloseHandle(hRadio);
	BluetoothFindRadioClose(hFind);

	if (res != ERROR_SUCCESS)
		return VM_BT_CM_ERR_NOT_SUPPORT;

	*vm_info = radio_info_to_mre(info);

	return VM_BT_CM_ERR_SUCCESS;
}

void BluetoothWindows::refresh_cached_devs(vm_srv_bt_cm_dev_type_enum dev_type) {
	cached_devs.clear();

	BLUETOOTH_DEVICE_SEARCH_PARAMS sp = {};
	sp.dwSize = sizeof(sp);
	sp.fIssueInquiry = FALSE;
	sp.cTimeoutMultiplier = 0;
	sp.hRadio = NULL;

	switch (dev_type) {
	case VM_SRV_BT_CM_PAIRED_DEV:
		sp.fReturnAuthenticated = TRUE;
		break;
	case VM_SRV_BT_CM_RECENT_USED_DEV:
		sp.fReturnRemembered = TRUE;
		sp.fReturnConnected = TRUE;
		break;
	case VM_SRV_BT_CM_ALL_DEV:
	default:
		sp.fReturnAuthenticated = TRUE;
		sp.fReturnRemembered = TRUE;
		sp.fReturnConnected = TRUE;
		break;
	}

	BLUETOOTH_DEVICE_INFO dev_info = {};
	dev_info.dwSize = sizeof(dev_info);

	HBLUETOOTH_DEVICE_FIND hFind = BluetoothFindFirstDevice(&sp, &dev_info);
	if (!hFind)
		return;

	do {
		vm_srv_bt_cm_dev_struct mre_dev = dev_info_to_mre(dev_info);;

		cached_devs.push_back(mre_dev);
	} while (BluetoothFindNextDevice(hFind, &dev_info));

	BluetoothFindDeviceClose(hFind);
}

int BluetoothWindows::get_dev_num(vm_srv_bt_cm_dev_type_enum dev_type) {
	std::lock_guard<std::mutex> lock(dev_mutex);

	if (dev_type == VM_SRV_BT_CM_DISCOVERED_DEV)
		return (int)discovered_devs.size();

	refresh_cached_devs(dev_type);
	return (int)cached_devs.size();
}

VMINT BluetoothWindows::get_dev_info_by_index(VMUINT idx, vm_srv_bt_cm_dev_type_enum dev_type, vm_srv_bt_cm_dev_struct* info) {
	if (!info)
		return VM_BT_CM_ERR_BAD_PARAM;

	std::lock_guard<std::mutex> lock(dev_mutex);

	const auto& list = (dev_type == VM_SRV_BT_CM_DISCOVERED_DEV) ? discovered_devs : cached_devs;
	if (idx >= list.size())
		return VM_BT_CM_ERR_BAD_PARAM;

	*info = list[idx];
	return VM_BT_CM_ERR_SUCCESS;
}

std::shared_ptr<class IBluetoothSppService> BluetoothWindows::get_spp_service() {
	return std::make_shared<BluetoothSppServiceWindows>();
}

BluetoothWindows::~BluetoothWindows() {
	searching = false;
	if (search_thread.joinable())
		search_thread.join();
}

// BluetoothSppServiceWindows

int BluetoothSppServiceWindows::close() {
	running = false;

	if (sdp_registered) {
		WSASetServiceW(&qs, RNRSERVICE_DELETE, 0);
		sdp_registered = false;
	}

	if (listen_sock != INVALID_SOCKET) {
		closesocket(listen_sock);
		listen_sock = INVALID_SOCKET;
	}

	if (accept_thread.joinable())
		accept_thread.join();

	return VM_BT_SPP_ERR_SUCCESS;
}

static GUID make_bt_uuid16(uint16_t uuid16) {
	// Bluetooth Base UUID: 0000XXXX-0000-1000-8000-00805F9B34FB
	return { uuid16, 0x0000, 0x1000, { 0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB } };
}

int BluetoothSppServiceWindows::bind(uint16_t uuid) {
	if (listen_sock != INVALID_SOCKET)
		return VM_BT_SPP_ERR_BAD_PARAM;

	listen_sock = socket(AF_BTH, SOCK_STREAM, BTHPROTO_RFCOMM);
	if (listen_sock == INVALID_SOCKET)
		return VM_BT_SPP_ERR_LOGICAL;

	local_addr = {};
	local_addr.addressFamily = AF_BTH;
	local_addr.port = BT_PORT_ANY;

	if (::bind(listen_sock, (SOCKADDR*)&local_addr, sizeof(local_addr)) == SOCKET_ERROR) {
		closesocket(listen_sock);
		listen_sock = INVALID_SOCKET;
		return VM_BT_SPP_ERR_LOGICAL;
	}

	int addr_len = sizeof(local_addr);
	if (getsockname(listen_sock, (SOCKADDR*)&local_addr, &addr_len) == SOCKET_ERROR) {
		closesocket(listen_sock);
		listen_sock = INVALID_SOCKET;
		return VM_BT_SPP_ERR_LOGICAL;
	}

	service_guid = make_bt_uuid16(uuid);

	cs_addr.LocalAddr.lpSockaddr = (LPSOCKADDR)&local_addr;
	cs_addr.LocalAddr.iSockaddrLength = sizeof(local_addr);
	cs_addr.RemoteAddr.lpSockaddr = (LPSOCKADDR)&local_addr;
	cs_addr.RemoteAddr.iSockaddrLength = sizeof(local_addr);
	cs_addr.iSocketType = SOCK_STREAM;
	cs_addr.iProtocol = BTHPROTO_RFCOMM;

	qs.dwSize = sizeof(qs);
	qs.lpszServiceInstanceName = (LPWSTR)service_name.c_str();
	qs.lpServiceClassId = &service_guid;
	qs.dwNameSpace = NS_BTH;
	qs.dwNumberOfCsAddrs = 1;
	qs.lpcsaBuffer = &cs_addr;

	if (WSASetServiceW(&qs, RNRSERVICE_REGISTER, 0) == SOCKET_ERROR) {
		closesocket(listen_sock);
		listen_sock = INVALID_SOCKET;
		return VM_BT_SPP_ERR_LOGICAL;
	}
	sdp_registered = true;

	if (::listen(listen_sock, SOMAXCONN) == SOCKET_ERROR) {
		close();
		return VM_BT_SPP_ERR_LOGICAL;
	}

	running = true;
	accept_thread = std::thread([this]() {
		while (running) {
			SOCKADDR_BTH client_addr = {};
			int client_len = sizeof(client_addr);

			SOCKET client_sock = ::accept(listen_sock, (SOCKADDR*)&client_addr, &client_len);
			if (client_sock == INVALID_SOCKET) {
				if (!running)
					break;
				continue;
			}

			vm_srv_bt_cm_bt_addr bt_addr = {};
			bt_mac_conv_to_mre((uint8_t*)&bt_addr, (uint8_t*)&client_addr.btAddr);

			auto spp = std::make_shared<BluetoothSppSock>(weak_from_this(), bt_addr);

			if (!spp->assign_socket(client_sock, AF_BTH, BTHPROTO_RFCOMM)) {
				closesocket(client_sock);
				continue;
			}


			push_event(VM_SRV_SPP_EVENT_AUTHORIZE, true, spp);
		}
		});

	push_event(VM_SRV_SPP_EVENT_START, true);
	return VM_BT_SPP_ERR_SUCCESS;
}

int BluetoothSppServiceWindows::connect(
	const vm_srv_bt_cm_bt_addr* bt_addr,
	void* buf, uint32_t tx_size, uint32_t rx_size,
	uint16_t uuid) 
{
	if (!bt_addr)
		return VM_BT_SPP_ERR_BAD_PARAM;

	vm_srv_bt_cm_bt_addr target_addr = *bt_addr;
	auto weak_self = weak_from_this();

	std::thread([weak_self, target_addr, uuid, buf, tx_size, rx_size]() {
		SOCKET sock = ::socket(AF_BTH, SOCK_STREAM, BTHPROTO_RFCOMM);
		if (sock == INVALID_SOCKET) {
			if (auto self = weak_self.lock())
				self->push_event(VM_SRV_SPP_EVENT_CONNECT, false, -1);
			return;
		}

		SOCKADDR_BTH addr = {};
		addr.addressFamily = AF_BTH;
		addr.btAddr = {};
		bt_mac_conv_from_mre((uint8_t*)&addr.btAddr, (uint8_t*)&target_addr);
		addr.serviceClassId = make_bt_uuid16(uuid);
		addr.port = 0;

		if (::connect(sock, (SOCKADDR*)&addr, sizeof(addr)) == SOCKET_ERROR) {
			closesocket(sock);
			if (auto self = weak_self.lock())
				self->push_event(VM_SRV_SPP_EVENT_CONNECT, false, -1);
			return;
		}

		auto self = weak_self.lock();
		if (!self) {
			closesocket(sock);
			return;
		}

		auto spp = std::make_shared<BluetoothSppSock>(weak_self, target_addr);
		if (!spp->assign_socket(sock, AF_BTH, BTHPROTO_RFCOMM)) {
			closesocket(sock);
			self->push_event(VM_SRV_SPP_EVENT_CONNECT, false, -1);
			return;
		}

		self->push_event(VM_SRV_SPP_EVENT_CONNECT, true, spp);

		}).detach();

	return VM_BT_SPP_ERR_SUCCESS;
}

BluetoothSppServiceWindows::~BluetoothSppServiceWindows() {
	close();
}

#endif // HOST_BT && WIN32