#pragma once

// clang doesn't provide __rdtsc for ARM64EC, but pfc/timers.h needs it (for profiling helpers only)
#if defined(__clang__) && defined(_M_ARM64EC)

#include <intrin.h>

static __inline unsigned __int64 __rdtsc()
{
	return _ReadStatusReg(0x5F02); // CNTVCT_EL0
}

#endif
