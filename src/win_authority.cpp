#include "client.h"

static bool is_addr_safe(size_t addr) {
	__try {
		*(volatile unsigned char*)(addr); // volatile: the read must not be optimized away
	} __except (1) {
		return false;
	}
	return true;
}

// CoDMP.exe 1.5 (retail or Steam): version string at a fixed .rdata address. CoDSP.exe and the
// United Offensive exes, which also load us as mss32.dll, don't have it there.
bool find_cod_version() {
	return is_addr_safe(0x5A60D0) && !strcmp((char*)0x5A60D0, "1.5");
}

// CoDUOMP.exe 1.51 (United Offensive, retail or Steam): same place in .rdata as 1.5's
bool find_cod_uo_version() {
	return is_addr_safe(0x593CB0) && !memcmp((char*)0x593CB0, "1.51\0\0\0\0win-x86", 16);
}

// CoDSP.exe 1.3, the singleplayer exe of a 1.5 install: "COD" "1.3" "win-x86" in .rdata
bool find_cod_uosp_version() {
	return is_addr_safe(0x5491F4) && !memcmp((char*)0x5491F4, "1.41\0\0\0\0win-x86", 16);
}

bool find_cod_sp_version() {
	return is_addr_safe(0x5565A8) && !memcmp((char*)0x5565A8, "COD\0" "1.3\0" "win-x86", 16);
}
