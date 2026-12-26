#include <gtest/gtest.h>
#include <MREngine.h>
#include <AppContext.h>
#include <vmpromng.h>
#include <vmtimer.h>

static int ProgramManager_parent = 0;

TEST(ProgramManager, SendMessage) {
	MREngine mrengine(false);

	auto entry = [] {
		ProgramManager_parent = vm_pmng_get_current_handle();

		vm_reg_msg_proc([](VM_P_HANDLE sender, VMUINT msg_id, VMINT wparam, VMINT lparam) -> VMINT {
			EXPECT_NE(sender, ProgramManager_parent);
			EXPECT_EQ(vm_pmng_get_current_handle(), ProgramManager_parent);
			EXPECT_EQ(msg_id, VM_MESSAGE_ID_BASE + 1);
			vm_exit_app();
			return wparam * 10 + lparam;
		});

		auto entry2 = [] {
			int self = vm_pmng_get_current_handle();

			EXPECT_EQ(vm_send_msg(ProgramManager_parent, VM_MESSAGE_ID_BASE + 1, 4, 2), 42);
			EXPECT_EQ(vm_pmng_get_current_handle(), self);
			EXPECT_EQ(vm_send_msg(self, VM_MESSAGE_ID_BASE + 1, 4, 2), 0);
			EXPECT_LT(vm_send_msg(1000, VM_MESSAGE_ID_BASE + 1, 4, 2), 0);

			vm_exit_app();
		};

		AppContext::push_event(Event::launch{ Event::native_app{entry2, u8"Child"} });
	};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Parent"} });
	mrengine.appManager.start_local(true);
}

TEST(ProgramManager, StateAndProperty) {
	MREngine mrengine(false);

	auto entry = [] {
		ProgramManager_parent = vm_pmng_get_current_handle();
		EXPECT_EQ(vm_pmng_state(VM_PMNG_CUR_HANDLE), VM_PMNG_FOREGROUND);
		EXPECT_EQ(vm_pmng_state(1000), VM_PMNG_UNLOAD);

		auto entry2 = [] {
			int self = vm_pmng_get_current_handle();

			EXPECT_EQ(vm_pmng_state(self), VM_PMNG_FOREGROUND);
			EXPECT_EQ(vm_pmng_state(ProgramManager_parent), VM_PMNG_INACTIVE);

			vm_process_property property;
			EXPECT_EQ(vm_pmng_get_process_property(self, &property), VM_PMNG_OP_OK);
			EXPECT_EQ(property.pHandle, self);
			EXPECT_EQ(property.pParentHandle, ProgramManager_parent);
			EXPECT_EQ(property.status, VM_PMNG_FOREGROUND);

			EXPECT_LT(vm_pmng_get_process_property(1000, &property), 0);
			EXPECT_LT(vm_pmng_get_process_property(self, nullptr), 0);

			vm_exit_app();
			EXPECT_EQ(vm_pmng_state(self), VM_PMNG_CLOSING);
		};

		AppContext::push_event(Event::launch{ Event::native_app{entry2, u8"Child"}, vm_pmng_get_current_handle() });

		vm_create_timer_ex(20, [](int) {
			if (vm_pmng_state(VM_PMNG_CUR_HANDLE) == VM_PMNG_FOREGROUND)
				vm_exit_app();
		});
	};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Parent"} });
	mrengine.appManager.start_local(true);
}

TEST(ProgramManager, HandleOfAnAppThatDoesNotRun) {
	MREngine mrengine(false);

	auto entry = [] {
		EXPECT_EQ(vm_pmng_get_handle((VMWSTR)u"e:\\not_running.vxp"), 0);
		EXPECT_EQ(vm_pmng_get_handle(nullptr), 0);
		vm_exit_app();
	};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Test"} });
	mrengine.appManager.start_local(true);
}
