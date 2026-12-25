/* Freestanding single-thread ABI for Blood 0.0.22. Never continue after a trap. */
#include "device/device.h"
_Static_assert(sizeof(size_t)==4,"32-bit target expected");
static void *active;
__attribute__((noreturn)) static void trap(unsigned code, int fn, int site) {
    (void)fn; (void)site;
    volatile uint32_t *data=(void*)0x60038000u, *conf=(void*)0x60038004u;
    const char *s="BLOOD TRAP ";
    for (;*s;s++) if (*conf&2) *data=*s;
    *data='0'+code; *data=10; *conf=1;
    for(;;) __asm__ volatile("nop");
}
#define TRAP(name,id) \
    __attribute__((noreturn)) void __blood_trap_##name##_id(int32_t fn,int32_t site) { trap(id,fn,site); }
TRAP(integer_overflow,1)
TRAP(assertion_failed,2)
TRAP(bounds_check,3)
TRAP(division_by_zero,4)
TRAP(shift_out_of_bounds,5)
void __blood_export_enter(void *frame,void *arena,uint64_t mark) {
    if (active || (uintptr_t)arena!=1 || mark!=0) trap(6,0,0);
    active=frame;
}
void __blood_export_leave(void *frame) {
    if (active!=frame) trap(7,0,0);
    active=0;
}
