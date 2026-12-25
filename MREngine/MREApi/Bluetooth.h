#pragma once
#include "ItemsMng.h"
#include "../Memory.h"
#include <vmsys.h>
#include <variant>
#include <memory>
#include <vmbtspp.h>

class IBluetoothSppService;
class IBluetoothSpp;

class SppEventBridge {
	typedef struct {
		VMINT res_hd;
		emuptr_t user_data;
		VMINT ret;
		VMINT conn_id;
	}vm_srv_spp_event_cntx_emu;

	vm_srv_spp_event_cntx_emu* event_emu = nullptr;
	vm_srv_spp_event_cntx* event_host = nullptr;

	bool is_native = false;
public:

	SppEventBridge(vm_srv_spp_event_cntx* event_host, bool is_native) {
		this->is_native = is_native;
		this->event_host = event_host;
		if (!is_native && event_host) {
			event_emu = (vm_srv_spp_event_cntx_emu*)Memory::shared_malloc(sizeof(vm_srv_spp_event_cntx_emu));
			if (!event_emu)
				return;

			event_emu->res_hd = event_host->res_hd;
			event_emu->user_data = ADDRESS_TO_EMU(event_host->user_data);
			event_emu->ret = event_host->ret;
			event_emu->conn_id = event_host->conn_id;
		}
	}

	void* get() {
		return is_native ? (void*)event_host : (void*)event_emu;
	}

	~SppEventBridge() {
		if (event_emu)
			Memory::shared_free(event_emu);
	}
};

namespace Event {
	struct btcm_activate {
		int result;
	};

	struct btcm_deactivate {
		int result;
	};

	struct btcm_inquiry_indication {
		int discovered_dev_num;
	};

	struct btcm_inquiry_complete {
		int result;
		bool is_cancelled;
	};

	struct btcm_set_visibility {
		int result;
		bool is_from_mmi;
	};

	struct btcm_set_name {
		int result;
	};

	struct btcm_ev {
		std::variant<btcm_activate, btcm_deactivate,
			btcm_inquiry_indication, btcm_inquiry_complete,
			btcm_set_visibility, btcm_set_name> data;
	};

	struct btspp_ev {
		uint32_t event;
		void (*callback)(VMUINT evt, void* param, void* user_data);
		void* user_data;
		VMINT res_hd;
		VMINT ret;
		std::variant<VMINT, std::shared_ptr<IBluetoothSpp>> conn;
	};

	struct bt_ev {
		int phandle;
		std::variant<btcm_ev, btspp_ev> data;
	};
}

namespace MREApi {
	struct btcm_el {
		void (*callback)(VMUINT evt, void* param, void* user_data) = nullptr;
		VMUINT evt_mask = 0;
		void* user_data = nullptr;
	};

	class AppBT {
	public:
		ItemsMng<btcm_el, true> btcms;

		ItemsMng<std::shared_ptr<IBluetoothSppService>, true> btspp_servs;
		ItemsMng<std::shared_ptr<IBluetoothSpp>, true> btspps;

		void proccess_spp_event(Event::btspp_ev ev);
		void proccess_cm_event(Event::btcm_ev ev);
	};
};