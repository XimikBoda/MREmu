#include <gtest/gtest.h>
#include <MREngine.h>
#include <AppContext.h>
#include <vmsys.h>

struct ExitGuard { 
	~ExitGuard() { 
		vm_exit_app(); 
	} 
};

TEST(Memory, MallocZeroSize) {
	MREngine mrengine(false);

	auto entry = [] {
		ExitGuard exit_guard;

		EXPECT_EQ(vm_malloc(0), nullptr);
		EXPECT_EQ(vm_calloc(0), nullptr);
		EXPECT_EQ(vm_realloc(0, 0), nullptr);
		};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Test"} });
	mrengine.appManager.start_local(true);
}

TEST(Memory, MemSizeForTests) {
	MREngine mrengine(false);

	auto entry = [] {
		ExitGuard exit_guard;

		malloc_stat_t* ms = vm_get_malloc_stat();
		ASSERT_NE(ms, nullptr);

		EXPECT_GE(ms->avail_heap_size, 512);
		};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Test"} });
	mrengine.appManager.start_local(true);
}

TEST(Memory, MallocTooBigSize) {
	MREngine mrengine(false);

	auto entry = [] {
		ExitGuard exit_guard;

		malloc_stat_t* ms = vm_get_malloc_stat();
		ASSERT_NE(ms, nullptr);

		int size = ms->avail_heap_size + 10;

		EXPECT_EQ(vm_malloc(size), nullptr);
		EXPECT_EQ(vm_calloc(size), nullptr);
		EXPECT_EQ(vm_realloc(0, size), nullptr);
		};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Test"} });
	mrengine.appManager.start_local(true);
}

TEST(Memory, CallocMemIsZeros) {
	MREngine mrengine(false);

	auto entry = [] {
		ExitGuard exit_guard;

		const int size = 1024;

		uint8_t* dirty = (uint8_t*)vm_malloc(size);
		ASSERT_NE(dirty, nullptr);
		memset(dirty, 0xAA, size);
		vm_free(dirty);

		uint8_t* ptr = (uint8_t*)vm_calloc(size);
		ASSERT_NE(ptr, nullptr);

		std::vector<uint8_t> zeros(size, 0);
		EXPECT_EQ(memcmp(ptr, zeros.data(), size), 0);

		};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Test"} });
	mrengine.appManager.start_local(true);
}

TEST(Memory, ReallocCopy) {
	MREngine mrengine(false);

	auto entry = [] {
		ExitGuard exit_guard;

		const int size = 1024;
		std::vector<uint8_t> data(size);
		for (int i = 0; i < size; ++i)
			data[i] = rand() % 256;

		uint8_t* prt1 = (uint8_t*)vm_malloc(size);
		uint8_t* prt2 = (uint8_t*)vm_malloc(size);

		EXPECT_NE(prt1, nullptr);
		EXPECT_NE(prt2, nullptr);
		EXPECT_NE(prt1, prt2);

		memcpy(prt1, data.data(), size);

		uint8_t* prt1_r = (uint8_t*)vm_realloc(prt1, size * 2);
		EXPECT_NE(prt1_r, nullptr);
		EXPECT_NE(prt1, prt1_r); // no copy in test

		EXPECT_EQ(memcmp(prt1_r, data.data(), size), 0);

		uint8_t* prt1_r2 = (uint8_t*)vm_realloc(prt1_r, size / 2);
		EXPECT_NE(prt1_r2, nullptr);

		EXPECT_EQ(memcmp(prt1_r2, data.data(), size / 2), 0);

		uint8_t* prt1_r3 = (uint8_t*)vm_realloc(prt1_r, size);
		EXPECT_NE(prt1_r3, nullptr);

		EXPECT_EQ(memcmp(prt1_r2, data.data(), size / 2), 0);
		};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Test"} });
	mrengine.appManager.start_local(true);
}

TEST(Memory, ReallocNotLoseData) {
	MREngine mrengine(false);

	auto entry = [] {
		ExitGuard exit_guard;

		malloc_stat_t* ms = vm_get_malloc_stat();
		ASSERT_NE(ms, nullptr);
		int free_size1 = ms->avail_heap_size;

		const int size = 1024;
		std::vector<uint8_t> data(size);
		for (int i = 0; i < size; ++i)
			data[i] = rand() % 256;

		uint8_t* prt1 = (uint8_t*)vm_malloc(size);

		EXPECT_NE(prt1, nullptr);

		memcpy(prt1, data.data(), size);

		ms = vm_get_malloc_stat();
		ASSERT_NE(ms, nullptr);
		int free_size2 = ms->avail_heap_size;
		ASSERT_NE(free_size1, free_size2);

		uint8_t* prt1_r = (uint8_t*)vm_realloc(prt1, free_size1 * 2);
		EXPECT_EQ(prt1_r, nullptr);

		ms = vm_get_malloc_stat();
		ASSERT_NE(ms, nullptr);
		int free_size3 = ms->avail_heap_size;
		ASSERT_EQ(free_size2, free_size3);

		EXPECT_EQ(memcmp(prt1, data.data(), size), 0);
		};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Test"} });
	mrengine.appManager.start_local(true);
}

TEST(Memory, ReallocZeroDoesNotFree) {
	MREngine mrengine(false);

	auto entry = [] {
		ExitGuard exit_guard;

		const int size = 1024;
		uint8_t* ptr = (uint8_t*)vm_malloc(size);
		ASSERT_NE(ptr, nullptr);
		memset(ptr, 0x5A, size);

		malloc_stat_t* ms = vm_get_malloc_stat();
		ASSERT_NE(ms, nullptr);
		int avail_before = ms->avail_heap_size;

		EXPECT_EQ(vm_realloc(ptr, 0), nullptr);
		EXPECT_EQ(vm_realloc(ptr, -10), nullptr);

		EXPECT_EQ(vm_get_malloc_stat()->avail_heap_size, avail_before);
		EXPECT_EQ(ptr[0], 0x5A);
		EXPECT_EQ(ptr[size - 1], 0x5A);

		vm_free(ptr);
		EXPECT_GT(vm_get_malloc_stat()->avail_heap_size, avail_before);
		};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Test"} });
	mrengine.appManager.start_local(true);
}

TEST(Memory, ReallocInvalidPointerReturnsNull) {
	MREngine mrengine(false);

	auto entry = [] {
		struct ExitGuard { ~ExitGuard() { vm_exit_app(); } } guard;

		const int size = 1024;
		uint8_t* ptr = (uint8_t*)vm_malloc(size);
		ASSERT_NE(ptr, nullptr);

		malloc_stat_t* ms = vm_get_malloc_stat();
		ASSERT_NE(ms, nullptr);
		int avail_before = ms->avail_heap_size;

		int stack_var = 0;
		EXPECT_EQ(vm_realloc(ptr + 4, size * 2), nullptr);
		EXPECT_EQ(vm_realloc(&stack_var, 64), nullptr);

		EXPECT_EQ(vm_get_malloc_stat()->avail_heap_size, avail_before);

		vm_free(ptr + 4);
		EXPECT_EQ(vm_get_malloc_stat()->avail_heap_size, avail_before);

		vm_free(ptr);
		EXPECT_GT(vm_get_malloc_stat()->avail_heap_size, avail_before);
		};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Test"} });
	mrengine.appManager.start_local(true);
}

TEST(Memory, StatMallocCallocFree) {
	MREngine mrengine(false);

	auto entry = [] {
		ExitGuard guard;

		malloc_stat_t* ms = vm_get_malloc_stat();
		ASSERT_NE(ms, nullptr);
		const malloc_stat_t init = *ms;
		const VMINT total = init.current + init.avail_heap_size;

		void* p1 = vm_malloc(1024);
		ASSERT_NE(p1, nullptr);
		EXPECT_EQ(vm_get_malloc_stat(), ms);
		EXPECT_EQ(ms->malloc_count, init.malloc_count + 1);
		EXPECT_EQ(ms->free_count, init.free_count);
		EXPECT_EQ(ms->current, init.current + 1024);
		EXPECT_EQ(ms->peak, std::max(init.peak, init.current + 1024));
		EXPECT_EQ(ms->avail_heap_size, init.avail_heap_size - 1024);
		EXPECT_EQ(ms->current + ms->avail_heap_size, total);

		void* p2 = vm_calloc(512);
		ASSERT_NE(p2, nullptr);
		EXPECT_EQ(ms->malloc_count, init.malloc_count + 2);
		EXPECT_EQ(ms->current, init.current + 1536);
		EXPECT_EQ(ms->peak, std::max(init.peak, init.current + 1536));
		EXPECT_EQ(ms->avail_heap_size, init.avail_heap_size - 1536);

		const VMINT high_peak = ms->peak;

		vm_free(p1);
		EXPECT_EQ(ms->free_count, init.free_count + 1);
		EXPECT_EQ(ms->current, init.current + 512);
		EXPECT_EQ(ms->avail_heap_size, init.avail_heap_size - 512);
		EXPECT_EQ(ms->peak, high_peak);

		void* p3 = vm_malloc(256);
		ASSERT_NE(p3, nullptr);
		EXPECT_EQ(ms->peak, high_peak);

		vm_free(p3);
		vm_free(p2);
		EXPECT_EQ(ms->free_count, init.free_count + 3);
		EXPECT_EQ(ms->current, init.current);
		EXPECT_EQ(ms->avail_heap_size, init.avail_heap_size);
		EXPECT_EQ(ms->peak, high_peak);
		EXPECT_EQ(ms->fail_times, init.fail_times);
		};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Test"} });
	mrengine.appManager.start_local(true);
}

TEST(Memory, StatFailAndMaxFailSize) {
	MREngine mrengine(false);

	auto entry = [] {
		ExitGuard guard;

		malloc_stat_t* ms = vm_get_malloc_stat();
		ASSERT_NE(ms, nullptr);
		const malloc_stat_t init = *ms;

		const VMINT huge1 = init.avail_heap_size + 2048;
		const VMINT huge_smaller = init.avail_heap_size + 512;
		const VMINT huge2 = init.avail_heap_size + 8192;

		EXPECT_EQ(vm_malloc(huge1), nullptr);
		EXPECT_EQ(ms->fail_times, init.fail_times + 1);
		EXPECT_EQ(ms->max_fail_size, huge1);
		EXPECT_EQ(ms->malloc_count, init.malloc_count);

		EXPECT_EQ(vm_malloc(huge_smaller), nullptr);
		EXPECT_EQ(ms->fail_times, init.fail_times + 2);
		EXPECT_EQ(ms->max_fail_size, huge1);

		EXPECT_EQ(vm_calloc(huge2), nullptr);
		EXPECT_EQ(ms->fail_times, init.fail_times + 3);
		EXPECT_EQ(ms->max_fail_size, huge2);

		EXPECT_EQ(vm_malloc(0), nullptr);
		EXPECT_EQ(ms->fail_times, init.fail_times + 4);
		EXPECT_EQ(ms->max_fail_size, huge2);

		EXPECT_EQ(vm_malloc(-100), nullptr);
		EXPECT_EQ(ms->fail_times, init.fail_times + 5);
		EXPECT_EQ(ms->max_fail_size, huge2);

		EXPECT_EQ(vm_calloc(0), nullptr);
		EXPECT_EQ(ms->fail_times, init.fail_times + 6);
		EXPECT_EQ(ms->max_fail_size, huge2);

		EXPECT_EQ(ms->malloc_count, init.malloc_count);
		EXPECT_EQ(ms->current, init.current);
		EXPECT_EQ(ms->avail_heap_size, init.avail_heap_size);
		};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Test"} });
	mrengine.appManager.start_local(true);
}

TEST(Memory, StatRealloc) {
	MREngine mrengine(false);

	auto entry = [] {
		ExitGuard guard;

		malloc_stat_t* ms = vm_get_malloc_stat();
		ASSERT_NE(ms, nullptr);
		const malloc_stat_t init = *ms;

		void* p1 = vm_malloc(1024);
		ASSERT_NE(p1, nullptr);

		void* p1_grow = vm_realloc(p1, 2048);
		ASSERT_NE(p1_grow, nullptr);
		p1 = p1_grow;
		EXPECT_EQ(ms->current, init.current + 2048);
		EXPECT_EQ(ms->avail_heap_size, init.avail_heap_size - 2048);
		EXPECT_GE(ms->peak, init.current + 2048);

		void* blocker = vm_malloc(512);
		ASSERT_NE(blocker, nullptr);

		void* p1_move = vm_realloc(p1, 4096);
		ASSERT_NE(p1_move, nullptr);
		p1 = p1_move;
		EXPECT_EQ(ms->current, init.current + 4096 + 512);
		EXPECT_EQ(ms->avail_heap_size, init.avail_heap_size - 4096 - 512);
		EXPECT_GE(ms->peak, ms->current);

		const VMINT peak_before_shrink = ms->peak;

		void* p1_shrink = vm_realloc(p1, 256);
		ASSERT_NE(p1_shrink, nullptr);
		p1 = p1_shrink;
		EXPECT_EQ(ms->current, init.current + 256 + 512);
		EXPECT_EQ(ms->avail_heap_size, init.avail_heap_size - 256 - 512);
		EXPECT_EQ(ms->peak, peak_before_shrink);

		const VMINT fail_before = ms->fail_times;
		const VMINT too_big = init.avail_heap_size + 4096;
		EXPECT_EQ(vm_realloc(p1, too_big), nullptr);
		EXPECT_EQ(ms->fail_times, fail_before + 1);
		EXPECT_EQ(ms->max_fail_size, too_big);
		EXPECT_EQ(ms->current, init.current + 256 + 512);

		EXPECT_EQ(vm_realloc(p1, 0), nullptr);
		EXPECT_EQ(ms->fail_times, fail_before + 2);
		EXPECT_EQ(ms->current, init.current + 256 + 512);

		vm_free(p1);
		vm_free(blocker);
		EXPECT_EQ(ms->current, init.current);
		EXPECT_EQ(ms->avail_heap_size, init.avail_heap_size);
		};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Test"} });
	mrengine.appManager.start_local(true);
}