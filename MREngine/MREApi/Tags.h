#pragma once
#include <vector>
#include <string>
#include <map>
#include <cstdint>

namespace MREApi {
	class Tags
	{
	public:
		enum class ZipType {
			None,
			ZLIB,
			LZMA
		};

		typedef std::vector<std::pair<int, std::u8string>> mstring;

		std::map<uint32_t, std::vector<uint8_t>> raw_tags;

		uint32_t tags_offset;

		bool load(std::vector<uint8_t>&file);

		bool is_ads();
		bool is_vre_ads();
		bool is_simple_ads();
		bool is_tags_ucs2();
		ZipType is_zipped();

		uint32_t get_ram();

		std::u8string get_dev_name();
		std::u8string get_app_name();

		std::u8string raw_to_u8(void* data, int size);

		bool is_tag_exist(int id);
		bool read_bool(int id);
		uint32_t read_uint32(int id);
		std::u8string read_string(int id);
		mstring read_mstring(int id);

		std::vector<uint8_t> get_raw_tag(int id);
	};
};
