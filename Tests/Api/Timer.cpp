#include <gtest/gtest.h>
#include <MREngine.h>
#include <AppContext.h>
#include <vmtimer.h>

TEST(Timer, CreatingTimers) {
	MREngine mrengine(false);

	auto entry = [] {
		for (int i = 0; i < 11; ++i) {
			int res = vm_create_timer(60 * 60 * 60, [](int i) {});
			EXPECT_EQ(res, i + 1);

			res = vm_create_timer_ex(60 * 60 * 60, [](int i) {});
			EXPECT_EQ(res, i + 1);
		}

		vm_exit_app();
	};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Timer"} });
	mrengine.appManager.start_local(true);
}

TEST(Timer, DestroyingTimers) {
	MREngine mrengine(false);

	auto entry = [] {
		{
			int t1 = vm_create_timer(60 * 60 * 60, [](int i) {});
			EXPECT_EQ(t1, 1);
			int dt1 = vm_delete_timer(t1);
			EXPECT_EQ(dt1, 0);

			int dt1_r = vm_delete_timer(t1);
			EXPECT_LT(dt1_r, 0);

			int t2 = vm_create_timer(60 * 60 * 60, [](int i) {});
			EXPECT_EQ(t1, t2);
			int dt2 = vm_delete_timer(t2);
			EXPECT_EQ(dt2, 0);
		}

		{
			int t1 = vm_create_timer_ex(60 * 60 * 60, [](int i) {});
			EXPECT_EQ(t1, 1);
			int dt1 = vm_delete_timer_ex(t1);
			EXPECT_EQ(dt1, 0);

			int dt1_r = vm_delete_timer_ex(t1);
			EXPECT_LT(dt1_r, 0);

			int t2 = vm_create_timer_ex(60 * 60 * 60, [](int i) {});
			EXPECT_EQ(t1, t2);
			int dt2 = vm_delete_timer_ex(t2);
			EXPECT_EQ(dt2, 0);
		}

		vm_exit_app();
		};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Timer"} });
	mrengine.appManager.start_local(true);
}

TEST(Timer, ReusingFreedSlot) {
	MREngine mrengine(false);

	auto entry = [] {
		int t1 = vm_create_timer(60 * 60 * 60, [](int i) {});
		int t2 = vm_create_timer(60 * 60 * 60, [](int i) {});
		int t3 = vm_create_timer(60 * 60 * 60, [](int i) {});

		EXPECT_EQ(vm_delete_timer(t2), 0);

		int t4 = vm_create_timer(60 * 60 * 60, [](int i) {});
		EXPECT_EQ(t4, t2);

		EXPECT_EQ(vm_delete_timer(t1), 0);

		int t5 = vm_create_timer(60 * 60 * 60, [](int i) {});
		EXPECT_EQ(t5, t1);

		EXPECT_EQ(vm_delete_timer(t3), 0);
		EXPECT_EQ(vm_delete_timer(t4), 0);
		EXPECT_EQ(vm_delete_timer(t5), 0);

		vm_exit_app();
	};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Timer"} });
	mrengine.appManager.start_local(true);
}

int DestroyingFromCallback_c = 0;
TEST(Timer, DestroyingFromCallback) {
	DestroyingFromCallback_c = 0;
	MREngine mrengine(false);

	auto entry = [] {
		for (int i = 0; i < 5; ++i) {
			vm_create_timer(10, [](int i) {
				int dt = vm_delete_timer(i);
				EXPECT_EQ(dt, 0);
				DestroyingFromCallback_c++;
				});

			vm_create_timer_ex(10, [](int i) {
				int dt = vm_delete_timer_ex(i);
				EXPECT_EQ(dt, 0);
				DestroyingFromCallback_c++;
				});
		}

		vm_create_timer_ex(100, [](int i) {
			EXPECT_EQ(DestroyingFromCallback_c, 2 * 5);
			vm_exit_app();
			});
		};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Timer"} });
	mrengine.appManager.start_local(true);
	EXPECT_EQ(DestroyingFromCallback_c, 2 * 5);
}

int PauseOnInactive_c = 0;
TEST(Timer, PauseOnInactive) {
	PauseOnInactive_c = 0;
	MREngine mrengine(false);

	auto entry = [] {
		vm_create_timer(50, [](int i) { // 3
			int dt = vm_delete_timer(i);
			EXPECT_EQ(PauseOnInactive_c, 2);
			PauseOnInactive_c++;
			});

		vm_create_timer_ex(10, [](int i) { //1
			int dt = vm_delete_timer_ex(i);
			EXPECT_EQ(PauseOnInactive_c, 0);
			PauseOnInactive_c++;

			auto entry2 = [] { // second app
				vm_create_timer_ex(100, [](int i) { // 2
					EXPECT_EQ(PauseOnInactive_c, 1);
					vm_exit_app();
					PauseOnInactive_c++;
					});
				};

			AppContext::push_event(Event::launch{ Event::native_app{entry2, u8"Timer2"} });
			});

		vm_create_timer_ex(200, [](int i) { // 4
			EXPECT_EQ(PauseOnInactive_c, 3);
			vm_exit_app();
			});
	};

	AppContext::push_event(Event::launch{ Event::native_app{entry, u8"Timer"} });
	mrengine.appManager.start_local(true);
	EXPECT_EQ(PauseOnInactive_c, 3);
}

