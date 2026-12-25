#include "BluetoothSppSock.h"
#if defined(HOST_BT)
#include <Network.h>

BluetoothSppSock::BluetoothSppSock(std::weak_ptr<IBluetoothSppService> serv, vm_srv_bt_cm_bt_addr bt_addr) 
    : socket(Network::getPtr()->get_context()) 
{
    this->serv = serv;
    this->bt_addr = bt_addr;
}

bool BluetoothSppSock::assign_socket(
    asio::generic::stream_protocol::socket::native_handle_type native_sock,
    int address_family, int protocol)
{
    asio::error_code ec;
    asio::generic::stream_protocol proto(address_family, protocol);

    socket.assign(proto, native_sock, ec);
    if (ec) 
        return false;

    socket.non_blocking(true, ec);
    return !ec;
}

void BluetoothSppSock::wait_for_read() {
    if (is_read_waiting.exchange(true)) return;
    is_read_waiting = true;

    auto self = shared_from_this();
    socket.async_wait(asio::socket_base::wait_read,
        [self, this](const asio::error_code& ec) {
            is_read_waiting = false;

            if (ec == asio::error::operation_aborted) return;

            if (serv.expired())
                return;

            if (!ec)
                push_event(VM_SRV_SPP_EVENT_READY_TO_READ, true);
            else if (ec == asio::error::eof)
                push_event(VM_SRV_SPP_EVENT_DISCONNECT, true);
            else
                push_event(VM_SRV_SPP_EVENT_DISCONNECT, true);
        });
}

void BluetoothSppSock::wait_for_write() {
    if (is_write_waiting.exchange(true)) return;
    is_write_waiting = true;

    auto self = shared_from_this();
    socket.async_wait(asio::socket_base::wait_write,
        [self, this](const asio::error_code& ec) {
            is_write_waiting = false;

            if (ec == asio::error::operation_aborted) return;

            if (!ec)
                push_event(VM_SRV_SPP_EVENT_READY_TO_WRITE, true);
            else
                push_event(VM_SRV_SPP_EVENT_DISCONNECT, true);
        });
}

int BluetoothSppSock::disconnect() {
    asio::error_code ec;
    if (socket.is_open()) {
        socket.cancel(ec);
        socket.close(ec);
    }
    return VM_BT_SPP_ERR_SUCCESS;
}

int BluetoothSppSock::write(const void* buf, uint32_t size) {
    asio::error_code ec;
    size_t bytes_write = socket.write_some(asio::buffer(buf, size), ec);

    if (ec == asio::error::would_block) {
        wait_for_write();
        return 0;
    }

    if (ec) return -1;

    if (bytes_write < size)
        wait_for_write();

    return bytes_write;
}

int BluetoothSppSock::read(void* buf, uint32_t size) {
    asio::error_code ec;
    size_t bytes_read = socket.read_some(asio::buffer(buf, size), ec);

    if (ec == asio::error::would_block) {
        wait_for_read();
        return 0;
    }

    if (ec) return -1;

    if (bytes_read < size)
        wait_for_read();

    return bytes_read;
}

int BluetoothSppSock::get_dev_addr(vm_srv_bt_cm_bt_addr* bt_addr) {
    if (!bt_addr)
        return VM_BT_SPP_ERR_BAD_PARAM;

    memcpy(bt_addr, &bt_addr, sizeof(vm_srv_bt_cm_bt_addr));
    return VM_BT_SPP_ERR_SUCCESS;
}

int BluetoothSppSock::on_connect_ev() {
    if (!socket.is_open())
        return VM_BT_SPP_ERR_BAD_PARAM;

    push_event(VM_SRV_SPP_EVENT_READY_TO_WRITE, true);

    wait_for_read();

    return VM_BT_SPP_ERR_SUCCESS;
}

int BluetoothSppSock::accept(void* buf, uint32_t tx_size, uint32_t rx_size) {
    if (!socket.is_open())
        return VM_BT_SPP_ERR_BAD_PARAM;

    push_event(VM_SRV_SPP_EVENT_CONNECT, true);
    push_event(VM_SRV_SPP_EVENT_READY_TO_WRITE, true);

    wait_for_read();

    return VM_BT_SPP_ERR_SUCCESS;
}

int BluetoothSppSock::reject() {
    asio::error_code ec;
    if (socket.is_open())
        socket.close(ec);

    return VM_BT_SPP_ERR_SUCCESS;
}

#endif // HOST_BT