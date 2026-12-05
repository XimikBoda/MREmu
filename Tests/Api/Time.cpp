#include <gtest/gtest.h>
#include <MREngine.h>
#include <AppContext.h>
#include <vmsys.h>

static std::time_t vm_time_to_epoch_as_utc(const vm_time_t& t) {
	std::tm tm_val = {};
	tm_val.tm_year = t.year - 1900;
	tm_val.tm_mon = t.mon - 1;
	tm_val.tm_mday = t.day;
	tm_val.tm_hour = t.hour;
	tm_val.tm_min = t.min;
	tm_val.tm_sec = t.sec;

#ifdef WIN32
	return _mkgmtime(&tm_val);
#else
	return timegm(&tm_val);
#endif
}
TEST(Time, GetTime) {
	std::time_t before = std::time(nullptr);

	vm_time_t time = {};
	ASSERT_EQ(vm_get_time(&time), 0);

	std::time_t after = std::time(nullptr);

	EXPECT_GE(time.year, 2020);
	EXPECT_GE(time.mon, 1);  EXPECT_LE(time.mon, 12);
	EXPECT_GE(time.day, 1);  EXPECT_LE(time.day, 31);
	EXPECT_GE(time.hour, 0); EXPECT_LE(time.hour, 23);
	EXPECT_GE(time.min, 0);  EXPECT_LE(time.min, 59);
	EXPECT_GE(time.sec, 0);  EXPECT_LE(time.sec, 59);

	std::tm tm_val = {};
	tm_val.tm_year = time.year - 1900;
	tm_val.tm_mon = time.mon - 1;
	tm_val.tm_mday = time.day;
	tm_val.tm_hour = time.hour;
	tm_val.tm_min = time.min;
	tm_val.tm_sec = time.sec;
	tm_val.tm_isdst = -1;

	std::time_t got = std::mktime(&tm_val);
	EXPECT_GE(got, before);
	EXPECT_LE(got, after);
}
TEST(Time, GetTimeNull) {
	int ret = vm_get_time(NULL);
	EXPECT_EQ(ret, -1);
}


TEST(Time, GetCurrUtcNull) {
	EXPECT_EQ(vm_get_curr_utc(nullptr), -1);
}

TEST(Time, GetCurrUtcMatchesLocalTime) {
	vm_time_t local = {};
	VMUINT rtc = 0;

	ASSERT_EQ(vm_get_time(&local), 0);
	ASSERT_EQ(vm_get_curr_utc(&rtc), 0);

	std::time_t local_as_utc = vm_time_to_epoch_as_utc(local);
	ASSERT_NE(local_as_utc, static_cast<std::time_t>(-1));

	EXPECT_NEAR(static_cast<double>(rtc), static_cast<double>(local_as_utc), 2.0);
}

TEST(Time, GetCurrUtcMonotonic) {
	VMUINT first = 0;
	VMUINT second = 0;

	ASSERT_EQ(vm_get_curr_utc(&first), 0);
	ASSERT_EQ(vm_get_curr_utc(&second), 0);

	EXPECT_GE(second, first);
}

TEST(Time, GetUtcNull) {
	EXPECT_EQ(vm_get_utc(nullptr), -1);
}

TEST(Time, GetUtcInCurrentRange) {
	std::time_t before = std::time(nullptr);

	VMUINT utc = 0;
	ASSERT_EQ(vm_get_utc(&utc), 0);

	std::time_t after = std::time(nullptr);

	EXPECT_GE(static_cast<std::time_t>(utc), before);
	EXPECT_LE(static_cast<std::time_t>(utc), after);
}

TEST(Time, GetUtcMonotonic) {
	VMUINT first = 0;
	VMUINT second = 0;

	ASSERT_EQ(vm_get_utc(&first), 0);
	ASSERT_EQ(vm_get_utc(&second), 0);

	EXPECT_GE(second, first);
}

TEST(Time, GetSysTimeZoneValidRange) {
	float tz = vm_get_sys_time_zone();

	EXPECT_FALSE(std::isnan(tz));
	EXPECT_FALSE(std::isinf(tz));

	EXPECT_GE(tz, -12.0f);
	EXPECT_LE(tz, 14.0f);
	EXPECT_NEAR(std::fmod(std::fabs(tz) * 4.0f, 1.0f), 0.0f, 1e-5f);
}

TEST(Time, UtcCurrUtcAndTimeZoneConsistent) {
	VMUINT utc = 0;
	VMUINT rtc = 0;

	ASSERT_EQ(vm_get_utc(&utc), 0);
	ASSERT_EQ(vm_get_curr_utc(&rtc), 0);
	float tz = vm_get_sys_time_zone();

	double diff_sec = static_cast<double>(rtc) - static_cast<double>(utc);
	double expected_sec = static_cast<double>(tz) * 3600.0;

	EXPECT_NEAR(diff_sec, expected_sec, 2.0);
}

TEST(Time, GetTickCountNonNegativeAndMonotonic) {
	VMINT t1 = vm_get_tick_count();
	VMINT t2 = vm_get_tick_count();

	EXPECT_GE(t1, 0);
	EXPECT_GE(t2, t1);
}

TEST(Time, GetTickCountAdvancesInMilliseconds) {
	using clock = std::chrono::steady_clock;

	auto start = clock::now();
	VMINT t1 = vm_get_tick_count();

	std::this_thread::sleep_for(std::chrono::milliseconds(50));

	VMINT t2 = vm_get_tick_count();
	auto end = clock::now();

	auto real_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
	VMINT tick_diff = t2 - t1;

	EXPECT_GT(tick_diff, 0);
	EXPECT_NEAR(static_cast<double>(tick_diff), static_cast<double>(real_ms), 20.0);
}