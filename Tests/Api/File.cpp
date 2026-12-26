#include <gtest/gtest.h>
#include <MREngine.h>
#include <AppContext.h>
#include <vmio.h>
#include <vmpromng.h>

static void write_byte(VMFILE f, char c) {
	VMUINT n = 0;
	EXPECT_EQ(vm_file_write(f, &c, 1, &n), 1);
}

static char read_byte(VMFILE f) {
	char c = 0;
	VMUINT n = 0;
	EXPECT_EQ(vm_file_seek(f, 0, BASE_BEGIN), 0);
	EXPECT_EQ(vm_file_read(f, &c, 1, &n), 1);
	return c;
}

TEST(File, ReusingFreedHandle) {
	MREngine mrengine(false);

	auto entry = [] {
		VMWSTR names[] = { (VMWSTR)u"e:\\test_a", (VMWSTR)u"e:\\test_b", (VMWSTR)u"e:\\test_c", (VMWSTR)u"e:\\test_d" };

		VMFILE a = vm_file_open(names[0], MODE_CREATE_ALWAYS_WRITE, 1);
		VMFILE b = vm_file_open(names[1], MODE_CREATE_ALWAYS_WRITE, 1);
		VMFILE c = vm_file_open(names[2], MODE_CREATE_ALWAYS_WRITE, 1);
		EXPECT_GT(a, 0);

		write_byte(a, 'a');
		write_byte(c, 'c');

		vm_file_close(b);
		VMFILE d = vm_file_open(names[3], MODE_CREATE_ALWAYS_WRITE, 1);
		EXPECT_GT(d, 0);
		EXPECT_NE(d, a);
		EXPECT_NE(d, c);

		write_byte(d, 'd');
		EXPECT_EQ(read_byte(a), 'a');
		EXPECT_EQ(read_byte(c), 'c');
		EXPECT_EQ(read_byte(d), 'd');

		vm_file_close(a);
		a = vm_file_open(names[0], MODE_READ, 1);
		EXPECT_GT(a, 0);
		EXPECT_EQ(read_byte(a), 'a');

		vm_file_close(a);
		vm_file_close(c);
		vm_file_close(d);

		for (auto name : names)
			vm_file_delete(name);

		vm_exit_app();
	};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"File"} });
	mrengine.appManager.start_local(true);
}
