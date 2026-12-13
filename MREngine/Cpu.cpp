#include "Cpu.h"
#include "Memory.h"
#include "Disassembler.h"
#include "Log.h"

#ifdef DEBUG_WINDOW
#include <imgui.h>
#include <imgui-SFML.h>
#endif

#include <unicorn/unicorn.h>

#ifdef CAPSTONE
#include <capstone/capstone.h>
Disassembler dism; //TODO
#endif

uc_engine* uc = 0;

namespace Cpu {
	void* stack_p = 0;
	size_t stack_size = 128 * 1024;

	constexpr int PREALLOC_CPUS = 4;

	std::vector<uc_engine*> ucs;
	int cur_cpu_id = -1;

	struct hook_t {
		int type; 
		void* callback; 
		void* user_data; 
		uint64_t begin; 
		uint64_t end;
	};

	std::vector<hook_t> hooks;


	static void write_reg(uc_engine* uc, int reg, unsigned int val) {
		uc_reg_write(uc, reg, &val);
	}

	void printREG(uc_engine* uc) {
		uint32_t v, cpsr;

		uc_reg_read(uc, UC_ARM_REG_CPSR, &cpsr);
		printf("==========================REG=================================\n");
		uc_reg_read(uc, UC_ARM_REG_R0, &v); printf(" R0=0x%08X\t", v);
		uc_reg_read(uc, UC_ARM_REG_R1, &v); printf("R1=0x%08X\t", v);
		uc_reg_read(uc, UC_ARM_REG_R2, &v); printf(" R2=0x%08X\t", v);
		uc_reg_read(uc, UC_ARM_REG_R3, &v); printf(" R3=0x%08X\tN:%d\n", v, (cpsr & (1 << 31)) >> 31);

		uc_reg_read(uc, UC_ARM_REG_R4, &v); printf(" R4=0x%08X\t", v);
		uc_reg_read(uc, UC_ARM_REG_R5, &v); printf("R5=0x%08X\t", v);
		uc_reg_read(uc, UC_ARM_REG_R6, &v); printf(" R6=0x%08X\t", v);
		uc_reg_read(uc, UC_ARM_REG_R7, &v); printf(" R7=0x%08X\tZ:%d\n", v, (cpsr & (1 << 30)) >> 30);

		uc_reg_read(uc, UC_ARM_REG_R8, &v); printf(" R8=0x%08X\t", v);
		uc_reg_read(uc, UC_ARM_REG_R9, &v); printf("R9=0x%08X\t", v);
		uc_reg_read(uc, UC_ARM_REG_R10, &v); printf("R10=0x%08X\t", v);
		uc_reg_read(uc, UC_ARM_REG_R11, &v); printf("R11=0x%08X\tC:%d\n", v, (cpsr & (1 << 29)) >> 29);

		uc_reg_read(uc, UC_ARM_REG_R12, &v); printf("R12=0x%08X\t", v);
		uc_reg_read(uc, UC_ARM_REG_SP, &v); printf("SP=0x%08X\t", v);
		uc_reg_read(uc, UC_ARM_REG_LR, &v); printf(" LR=0x%08X\t", v);
		uc_reg_read(uc, UC_ARM_REG_PC, &v); printf(" PC=0x%08X\tV:%d\tThumb:%d\n", v, (cpsr & (1 << 28)) >> 28, (cpsr & (1 << 5)) >> 5);
		printf("==============================================================\n");
	}

#ifdef DEBUG_WINDOW
	void imgui_REG() {
		uint32_t v, cpsr;
		std::string reg_nms[7] = { "SP", "LR", "PC", "N", "Z", "C", "V" };
		int reg_nbs[3] = { UC_ARM_REG_SP, UC_ARM_REG_LR, UC_ARM_REG_PC };

		uc_reg_read(uc, UC_ARM_REG_CPSR, &cpsr);

		if (ImGui::Begin("CPU REG")) {
			ImGui::PushItemWidth(80);
			for (int i = 0; i < 16; ++i) {
				std::string name = (i <= 12 ? ((i < 10 ? " R" : "R") + std::to_string(i)) : " " + reg_nms[i - 13]);
				int reg = (i <= 12 ? UC_ARM_REG_R0 + i : reg_nbs[i - 13]);
				uc_reg_read(uc, reg, &v);
				if (ImGui::InputScalar(name.c_str(), ImGuiDataType_U32, &v, 0, 0, "%08X", ImGuiInputTextFlags_CharsHexadecimal)) {
					uc_reg_write(uc, reg, &v);
				}
				ImGui::SameLine();
				if (i % 4 == 3) {
					if (ImGui::CheckboxFlags(reg_nms[i / 4 + 3].c_str(), &cpsr, 1 << (31 - i / 4)))
						uc_reg_write(uc, UC_ARM_REG_CPSR, &cpsr);
				}
			}

			ImGui::PopItemWidth();
			if (ImGui::Button("Print to console"))
				printREG(uc);
			if (ImGui::Button("Clear console"))
				system("cls");
		}
		ImGui::End();
	}
#endif

	static void print_code(unsigned char* data, int size) {
		printf("Code:");
		for (int i = 0; i < size; ++i)
			printf(" %#04X,", data[i]);
		printf("\n");
	}

	static void hook_code(uc_engine* uc, uint64_t address, uint32_t size, void* user_data)
	{
		printREG(uc);

		uint32_t cpsr;
		uc_reg_read(uc, UC_ARM_REG_CPSR, &cpsr);
		bool is_thumb = cpsr & (1 << 5);

		unsigned char code[8];
		uc_mem_read(uc, address, code, size);


#ifdef CAPSTONE
		cs_insn insn;
		if (dism.disasm_one(&insn, code, size, address, is_thumb))
			printf("0x%" PRIx64 ":\t%s\t%s\n", insn.address, insn.mnemonic, insn.op_str);
		else
			printf("Failed for disasm\n");
#endif

		print_code(code, size);
	}

	static void hook_stack(uc_engine* uc, uint64_t address, uint32_t size, void* user_data)
	{
		static int max_stack = 0;

		uint32_t sp;
		uc_reg_read(uc, UC_ARM_REG_SP, &sp);

		uint32_t pc;
		uc_reg_read(uc, UC_ARM_REG_PC, &pc);

		uint32_t used_stack = ADDRESS_TO_EMU(stack_p) + stack_size - sp;
		if (used_stack > max_stack) {
			spdlog::debug("{:1.1f} kb, {}, {:#010X}", used_stack / 1000.f, used_stack, pc);
			max_stack = used_stack;
		}
		
	}

	static void hook_read(uc_engine* uc, uc_mem_type type, uint64_t address, int size, int64_t value, void* user_data)
	{
		unsigned char code[8];
		uc_mem_read(uc, address, code, size);
		spdlog::debug(">>> Read block at {:#010X}, block size = {:#010X}", (uint32_t)address, size);
		print_code(code, size);
	}

	static void hook_write(uc_engine* uc, uc_mem_type type, uint64_t address, int size, int64_t value, void* user_data)
	{
		unsigned char code[8];
		uc_mem_read(uc, address, code, size);
		spdlog::debug(">>> Write block at {:#010X}, block size = {:#010X}, val = {:#010X}", (uint32_t)address, size, value);
		print_code(code, size);
	}

	static void hook_unaligned_access(uc_engine* uc, uc_mem_type type, uint64_t address, int size, int64_t value, void* user_data)
	{
		if (size > 1 && (address & (size - 1))) {
			uint32_t pc;
			uc_reg_read(uc, UC_ARM_REG_PC, &pc);

			uint32_t aligned_addr = address & ~3;
			uint32_t shift_bits = (address & 3) * 8;

			uint32_t real_pc = pc & ~1;

			if (type == UC_MEM_READ) {
				uint32_t unicorn_val = 0;
				uc_mem_read(uc, address, &unicorn_val, size);

				uint32_t aligned_word = 0;
				uc_mem_read(uc, aligned_addr, &aligned_word, 4);

				printf("\n[!] UNALIGNED READ!\n");
				printf("    Instruction PC : 0x%08X\n", real_pc);
				printf("    Memory Address : 0x%08X (Size: %d bytes)\n", (uint32_t)address, size);


				if (size == 4) {
					printf("    -> Unicorn gets: 0x%08X (Standard x86/ARMv7 behavior)\n", unicorn_val);
					uint32_t armv5_val = (aligned_word >> shift_bits) | (aligned_word << (32 - shift_bits));
					printf("    -> ARMv5TE gets: 0x%08X (Rotated right by %d bits!)\n", armv5_val, shift_bits);
				}
				else if (size == 2) {
					printf("    -> Unicorn gets: 0x%04X (Standard x86/ARMv7 behavior)\n", unicorn_val & 0xFFFF);
					uint16_t armv5_val = (uint16_t)(aligned_word & 0xFFFF);
					printf("    -> ARMv5TE gets: 0x%04X (UNPREDICTABLE! Usually forces aligned read)\n", armv5_val);
				}
			}
			else if (type == UC_MEM_WRITE) {
				printf("\n[!] UNALIGNED WRITE!\n");
				printf("    Instruction PC : 0x%08X\n", real_pc);
				printf("    Memory Address : 0x%08X (Size: %d bytes)\n", (uint32_t)address, size);
				printf("    Value Written  : 0x%08X\n", (uint32_t)value);

				printf("    -> Unicorn writes: 0x%08X to 0x%08X\n", (uint32_t)value, (uint32_t)address);
				printf("    -> ARMv5TE writes: 0x%08X to ALIGNED 0x%08X (Corrupting nearby data!)\n", (uint32_t)value, aligned_addr);
			}
		}
	}

	static bool hook_read_unmapped(uc_engine* uc, uc_mem_type type, uint64_t address, int size, int64_t value, void* user_data)
	{
		spdlog::error(">>> Try to read block at {:#010X}, block size = {:#010X}                  ---- UNMAPPED", (uint32_t)address, size);
		uc_mem_map(uc, (address / 0x1000) * 0x1000, 0x1000, UC_PROT_ALL);
		return true;
	}

	static bool hook_write_unmapped(uc_engine* uc, uc_mem_type type, uint64_t address, int size, int64_t value, void* user_data)
	{
		spdlog::error(">>> Try to write block at {:#010X}, block size = {:#010X}, val = {:#010X}  ---- UNMAPPED", (uint32_t)address, size, value);
		uc_mem_map(uc, (address / 0x1000) * 0x1000, 0x1000, UC_PROT_ALL);
		return true;
	}

	static uc_err apply_hook(uc_engine* uc, const hook_t& hook) {
		uc_hook dummy_handle;
		return uc_hook_add(uc, &dummy_handle, hook.type, hook.callback, hook.user_data, hook.begin, hook.end);
	}

	void init() {
		stack_p = Memory::shared_malloc(stack_size);
		if (stack_p == 0)
			abort();

		cur_cpu_id = -1;

#ifdef _DEBUG
		add_hook(UC_HOOK_MEM_READ_UNMAPPED, (void*)hook_read_unmapped, 0, 1, 0);
		add_hook(UC_HOOK_MEM_WRITE_UNMAPPED, (void*)hook_write_unmapped, 0, 1, 0);
#endif

		//add_hook(UC_HOOK_CODE, (void*)hook_stack, 0, 0, 0x100000000);

		//add_hook(UC_HOOK_MEM_WRITE | UC_HOOK_MEM_READ, (void*)hook_unaligned_access, 0, 1, 0);

		push_cpu();

		for (int i = 0; i < PREALLOC_CPUS; ++i) // Warm CPUs, without this it will crash on Android
			push_cpu();
		for (int i = 1; i < PREALLOC_CPUS; ++i)
			pop_cpu();
	}

	void deinit() {
		ucs.clear();
		hooks.clear();
	}

	void push_cpu() {
		cur_cpu_id++;

		if (cur_cpu_id >= ucs.size()) {
			if(cur_cpu_id > PREALLOC_CPUS)
				spdlog::warn("Creating uc_engine from hook at depth {}", cur_cpu_id);

			uc_engine* uc_l = 0;

			uc_err uc_er = uc_open(UC_ARCH_ARM, UC_MODE_THUMB, &uc_l);
			if (uc_er) {
				spdlog::error("Failed on uc_open() with error returned: {} ({})", 
					(int)uc_er, uc_strerror(uc_er));
				abort();
			}

			uc_er = uc_mem_map_ptr(uc_l, shared_memory_in_emu_start, shared_memory_size, UC_PROT_ALL, shared_memory_prt);
			if (uc_er) {
				spdlog::error("Failed on uc_mem_map_ptr() with error returned: {} ({})",
					(int)uc_er, uc_strerror(uc_er));
				abort();
			}

			for (auto& hook : hooks)
				apply_hook(uc_l, hook);

			ucs.push_back(uc_l);
			uc = uc_l;
		}
		else
			uc = ucs[cur_cpu_id];

		if (cur_cpu_id == 0) {
			write_reg(uc, UC_ARM_REG_SP, ADDRESS_TO_EMU(stack_p) + stack_size);
		}
		else {
			uc_engine* uc_prew = ucs[cur_cpu_id - 1];

			uc_err uc_er;

			uc_context* context;
			uc_er = uc_context_alloc(uc_prew, &context);
			uc_er = uc_context_save(uc_prew, context);

			uc_er = uc_context_restore(uc, context);
			uc_er = uc_context_free(context);
		}
	}

	void pop_cpu() {
		if (cur_cpu_id > 0)
			--cur_cpu_id;

		uc = ucs[cur_cpu_id];
	}

	void add_hook(int type, void* callback, void* user_data, uint64_t begin, uint64_t end) {
		hook_t hook = { type, callback, user_data, begin, end };

		for (auto& uc : ucs)
			apply_hook(uc, hook);

		hooks.push_back(hook);
	}

	void trace_on() {
		static bool active = false;
		if (!active) {
			add_hook(UC_HOOK_MEM_WRITE, (void*)hook_write, 0, 1, 0);
			add_hook(UC_HOOK_MEM_READ, (void*)hook_read, 0, 1, 0);
			add_hook(UC_HOOK_CODE, (void*)hook_code, 0, 0, 0x100000000);
			active = true;
		}
	}

	void stop() {
		uc_emu_stop(uc);
	}
};