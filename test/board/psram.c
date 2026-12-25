#define _GNU_SOURCE
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>
static uint32_t r[0xc6000/4];
#define REG(a) r[((a)-0x60000000u)/4]
#define MUX(i) REG(0x60009004u+4u*(i))
#define BIT(n) (1u<<(n))
#define M0(n) REG(0x60003000u+(n))
#define M1(n) REG(0x60002000u+(n))
#define TABLE(n) REG(0x600c5000u+4u*(n))
static const char* name;
#define CASE(s) (strcmp(name,s)==0)
static unsigned entries=96, init, writes, calls, feeds, maps, flushes, state;
static uint16_t mr01=0x0d45, mr23=0x0383;
static int hold;
static void mock_cmd(uint32_t num,uint8_t mode,uint32_t cmd,uint32_t clen,uint32_t addr,uint32_t alen,
                     uint32_t dummy,const uint8_t *src,uint32_t srcbits,uint8_t *dst,uint32_t dstbits,
                     uint32_t cs,_Bool erase) {
    assert(num==1 && mode==7 && clen==16 && alen==32 && cs==2 && !erase && init==1);
    assert((M0(0xec)&3)==0 && M0(0x14)==0x30103 && M1(0x14)==0x30103 && M0(0x50)==0x30103);
    assert((M1(0xe0)&2) && (MUX(26)&(7u<<12))==0);
    if (cmd==0x4040) {
        assert(!src && !srcbits && dst && dstbits==16 && dummy==18);
        assert(addr==0 || addr==2);
        memcpy(dst,addr ? &mr23:&mr01,2);
    } else {
        assert(cmd==0xc0c0 && !addr && !dummy && srcbits==16 && !dst && !dstbits && src);
        assert(src[1]==13 && src[0]==0x68);
        assert(!writes++);
        if (!CASE("bad-mr")) memcpy(&mr01,src,2);
    }
    M1(8)=M1(0x34)=M1(0x18)=M1(0x1c)=M1(0x20)=0x1234;
    calls++;
}
static void mock_pins(void) {assert(!init++);}
static void mock_swap(uint32_t n,_Bool a,_Bool b) {assert(n==1 && !a && !b);}
static void mock_suspend(void) { assert(!hold); hold=1; }
static int mock_map(uint32_t ext,uint32_t virt,uint32_t phys,uint32_t page,uint32_t pages,uint32_t fixed) {
    assert(hold && ext==BIT(15) && !phys && page==64 && pages==32 && !fixed);
    assert(virt==0x3c000000u+entries*65536u && entries+pages<=511);
    assert(calls==5 && writes==1 && init==1 && !maps++);
    assert((M0(0xec)&3)==2 && M0(0x50)==0x10001);
    assert(M0(0x14)==0x10001);
    assert((M0(0x44)&(31u<<18))==(31u<<18));
    assert((M0(0x40)&(63u<<6))==(17u<<6));
    assert((M0(0x40)&(63u<<22))==(7u<<22));
    assert((M0(0x40)&(63u<<14))==(31u<<14));
    assert((M0(0xe4)&15)==3 && M0(0x48)==0xf0000000 && M0(0x4c)==0xf0008080);
    if (CASE("map-fail")) return 1;
    for (unsigned i=0;i<pages;i++) {
        assert(TABLE(i+entries)==BIT(14));
        TABLE(i+entries)=BIT(15)|i;
    }
    if (CASE("alias-mmu")) TABLE(entries+10)=BIT(15);
    return 0;
}
static void mock_resume(uint32_t n) { assert(!n && hold); hold=0; }
static uint32_t mock_stop_autoload(void) { assert(!hold && !state); state=1; return 9; }
static void mock_writeback(uint32_t a,uint32_t b) {
    assert(state==1 && !(a&65535) && b==65536);
    state=2;
    if (CASE("flip") && flushes==31) ((uint32_t *)(uintptr_t)a)[201]^=4;
    if (CASE("stuck")) ((uint32_t *)(uintptr_t)a)[55]&=~BIT(0);
}
static void mock_autoload(uint32_t n) { assert(state==2 && n==9); state=3; }
static void mock_invalidate(uint32_t a,uint32_t b) {
    assert(state==3 && !(a&65535) && b==65536);
    state=0; flushes++;
}
static void device_feed(void) { assert(!hold); feeds++; }
#include "psram.inc"
int main(int argc,char**argv) {
    assert(argc==2); name=argv[1];
    for (unsigned i=0;i<512;i++) TABLE(i)=BIT(14);
    for (unsigned i=0;i<50;i++) TABLE(i)=i+1;
    TABLE(40)=BIT(14); /* Unmapped hole */
    TABLE(511)=77;     /* Last slot belongs to loader */
    REG(0x60007050u)=1u<<21;
    REG(0x60007054u)=1u<<3;
    M0(0x14)=BIT(31);
    M1(0x14)=0x30103;
    M0(8)=BIT(24);
    M0(0x40)=0x0055c070;
    M0(0xe4)=0x3020;
    if (CASE("160")) { M0(0xec)=2; M0(0x14)=0x10001; }
    if (CASE("offset")) { TABLE(333)=333; entries=334; }
    if (CASE("wrong-package")) REG(0x60007050u)=0;
    if (CASE("wrong-size")) REG(0x60007054u)=2u<<3;
    if (CASE("high-cap")) REG(0x60007058u)=BIT(19);
    if (CASE("pre-used")) TABLE(74)=BIT(15);
    if (CASE("no-room")) TABLE(480)=56;
    if (CASE("unsupported-clock")) M0(0xec)=3;
    if (CASE("bad-vendor")) mr01=0;
    if (CASE("bad-density")) mr23=2;
    if (CASE("ecc")) M0(0xdc)|=BIT(16);
    if (CASE("ddr")) M0(0xe0)|=1;
    uint32_t old[512]; memcpy(old,&TABLE(0),sizeof(old));
    uintptr_t ptr=0x3c000000u+entries*65536u;
    const size_t size=2097152;
    int fd=memfd_create("psram-fake",MFD_CLOEXEC);
    assert(fd>=0 && !ftruncate(fd,size));
    bool alias=CASE("alias-ram");
    for (unsigned i=0;i<32;i++) {
        void* a=(void *)(ptr+65536*i);
        assert(mmap(a,65536,PROT_READ|PROT_WRITE,MAP_SHARED|MAP_FIXED_NOREPLACE,fd,
                    alias && i==31 ? 0:65536*i)==a);
    }
    uint32_t core=M0(0xec), clock0=M0(0x14), clock1=M1(0x14);
    int32_t *buf=study_memory();
    assert(!hold && !state && M0(8)==BIT(24));
    assert(!M1(8) && !M1(0x34) && !M1(0x18) && !M1(0x1c) && !M1(0x20) && !M1(0xe0));
    for (unsigned i=0;i<512;i++) if (i<entries || i>=entries+32) assert(TABLE(i)==old[i]);
    if (CASE("standard") || CASE("160") || CASE("offset")) {
        assert((uintptr_t)buf==ptr && feeds==160 && flushes==64);
        for (unsigned i=0;i<524288;i++) assert(buf[i]==0);
        buf[1234]=201;
        assert(study_memory()==buf && buf[1234]==201);
        assert(M1(0x14)==(core==2 ? 0x30103:0x70307));
    } else {
        assert(!buf && !study_memory());
        if (!maps) {
            assert(M0(0xec)==core && M0(0x14)==clock0 && M1(0x14)==clock1 && !feeds);
            if (!CASE("bad-mr")) assert(!writes);
        }
        if (CASE("alias-ram") || CASE("flip") || CASE("stuck")) assert(flushes>=32);
        if (CASE("alias-mmu") || CASE("map-fail")) assert(maps==1 && !feeds);
    }
    assert(!munmap((void *)ptr,size));
    close(fd);
    return 0;
}
