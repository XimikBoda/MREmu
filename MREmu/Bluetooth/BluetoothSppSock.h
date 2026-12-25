#include <Bluetooth.h>
#if defined(HOST_BT)
#include <atomic>
#include <thread>

#include <asio/generic/stream_protocol.hpp>


class BluetoothSppSock : public IBluetoothSpp {
protected:
	asio::generic::stream_protocol::socket socket;
	std::atomic<bool> is_read_waiting = false;
	std::atomic<bool> is_write_waiting = false;

	vm_srv_bt_cm_bt_addr bt_addr = {};
public:

	BluetoothSppSock(std::weak_ptr<IBluetoothSppService> serv, vm_srv_bt_cm_bt_addr bt_addr);

	bool assign_socket(
		asio::generic::stream_protocol::socket::native_handle_type native_sock,
		int address_family, int protocol);

	void wait_for_read();
	void wait_for_write();

	int disconnect() override;

	int write(const void* buf, uint32_t size) override;

	int read(void* buf, uint32_t size) override;

	int get_dev_addr(vm_srv_bt_cm_bt_addr* bt_addr) override;

	int on_connect_ev() override;

	int accept(void* buf, uint32_t tx_size, uint32_t rx_size) override;

	int reject() override;

	virtual ~BluetoothSppSock() = default;
};

#endif // HOST_BT && WIN32