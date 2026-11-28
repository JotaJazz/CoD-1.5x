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
