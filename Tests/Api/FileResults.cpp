#include <gtest/gtest.h>
#include <MREngine.h>
#include <AppContext.h>
#include <vmio.h>
#include <vmpromng.h>
#include <vmsys.h>

static void create_file(VMWSTR name) {
	VMFILE f = vm_file_open(name, MODE_CREATE_ALWAYS_WRITE, 1);
	EXPECT_GE(f, 0);
	vm_file_close(f);
}

TEST(File, DeleteReportsFailure) {
	MREngine mrengine(false);

	auto entry = [] {
		VMWSTR dir = (VMWSTR)u"e:\\test_delete";
		VMWSTR file = (VMWSTR)u"e:\\test_delete\\file";

		create_file(file);

		EXPECT_NE(vm_file_delete(dir), 0); // not empty
		EXPECT_EQ(vm_file_delete(file), 0);
		EXPECT_NE(vm_file_delete(file), 0); // already gone
		EXPECT_EQ(vm_file_delete(dir), 0);

		vm_exit_app();
	};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"File"} });
	mrengine.appManager.start_local(true);
}

TEST(File, ModifyTimeMatchesClock) {
	MREngine mrengine(false);

	auto entry = [] {
		VMWSTR file = (VMWSTR)u"e:\\test_modify_time";
		create_file(file);

		vm_time_t now = {}, modified = {};
		EXPECT_EQ(vm_get_time(&now), 0);
		EXPECT_EQ(vm_file_get_modify_time(file, &modified), 0);

		EXPECT_EQ(modified.year, now.year);
		EXPECT_EQ(modified.mon, now.mon);
		EXPECT_EQ(modified.day, now.day);

		vm_file_delete(file);
		vm_exit_app();
	};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"File"} });
	mrengine.appManager.start_local(true);
}
