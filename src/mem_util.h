#pragma once

static void XUNLOCK(void *addr, size_t len) {
	DWORD tmp;
	VirtualProtect(addr, len, PAGE_EXECUTE_READWRITE, &tmp);
}

// Hooking

static void __nop(unsigned int off, int len) {
	DWORD tmp;
	VirtualProtect((void*)off, len, PAGE_EXECUTE_READWRITE, &tmp);
	memset((void*)off, 0x90, len);
	FlushInstructionCache(GetCurrentProcess(), (void*)off, len);
	VirtualProtect((void*)off, len, tmp, &tmp);
}

// 5 bytes: E9 and the relative target
static void __jmp(unsigned int off, unsigned int loc) {
	DWORD tmp;
	VirtualProtect((void*)off, 5, PAGE_EXECUTE_READWRITE, &tmp);
	*(unsigned char*)off = 0xe9;
	int foffset = loc - (off + 5);
	memcpy((void*)(off + 1), &foffset, 4);
	FlushInstructionCache(GetCurrentProcess(), (void*)off, 5);
	VirtualProtect((void*)off, 5, tmp, &tmp);
}

// retargets the relative call (or jmp) already there: its opcode is kept
static void __call(unsigned int off, unsigned int loc) {
	DWORD tmp;
	VirtualProtect((void*)off, 5, PAGE_EXECUTE_READWRITE, &tmp);
	int foffset = loc - (off + 5);
	memcpy((void*)(off + 1), &foffset, 4);
	FlushInstructionCache(GetCurrentProcess(), (void*)off, 5);
	VirtualProtect((void*)off, 5, tmp, &tmp);
}
