/* ESP32-S3 startup, core 0 only, entry from the resident IDF bootloader.
 * Window spill/fill sequences follow the LX7 windowed ABI. Adapted from
 * components/xtensa/xtensa_vectors.S (ESP-IDF v5.4.2), MIT.
 * Copyright (c) 2015-2019 Cadence Design Systems, Inc.
 * Portions copyright (c) 2016-2023 Espressif Systems (Shanghai) CO LTD
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to
 * deal in the Software without restriction, including without limitation the
 * rights to use, copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
 * IN THE SOFTWARE.
 */
.section .vectors,"ax",@progbits
.align 1024
.global device_vectors
device_vectors:
.macro window action, caller, tmp, count
    \action a0, \caller, -16
    .if \count > 4
        .ifc \action,s32e
            l32e a0, a1, -12
        .endif
    .endif
    \action a1, \caller, -12
    \action a2, \caller, -8
    .if \count > 4
        .ifc \action,l32e
            l32e \tmp, a1, -12
        .endif
    .endif
    \action a3, \caller, -4
    .if \count == 12
        \action a4, \tmp, -48
        \action a5, \tmp, -44
        \action a6, \tmp, -40
        \action a7, \tmp, -36
        \action a8, \tmp, -32
        \action a9, \tmp, -28
        \action a10, \tmp, -24
        \action a11, \tmp, -20
    .elseif \count == 8
        \action a4, \tmp, -32
        \action a5, \tmp, -28
        \action a6, \tmp, -24
        \action a7, \tmp, -20
    .endif
    .ifc \action,s32e
        rfwo
    .else
        rfwu
    .endif
.endm
    window s32e,a5,a0,4
.org 0x040
    window l32e,a5,a0,4
.org 0x080
    window s32e,a9,a0,8
.org 0x0c0
    window l32e,a9,a7,8
.org 0x100
    window s32e,a13,a0,12
.org 0x140
    window l32e,a13,a11,12
/* No interrupts enabled. Report faults from IRAM with no stack or flash. */
.irp off,0x180,0x1c0,0x200,0x240,0x280,0x2c0,0x300,0x340,0x3c0
.org \off
    movi a13, \off
    j .Lfault
.endr
.org 0x400
    j .Lfault
.align 4
.begin no-transform
.Lusb:    .word 0x60038000
.Ltime:   .word 8000000
/* a14/a15 hold the interrupted sp/a0. a13 is the vector. The bytes below
 * are written only to the USB serial/JTAG EP1 FIFO, never to flash or RAM. */
.macro put n
    movi a4, \n
    call0 .Lbyte
.endm
.macro number reg
    rsr a7, \reg
    call0 .Lhex
.endm
.Lfault:
    mov a15,a0
    mov a14,a1
    l32r a3,.Lusb
    l32r a12,.Ltime
.Lreport:
    put 10
    put 70
    put 32
    put 67
    put 61
    number EXCCAUSE
    put 32
    put 80
    put 67
    put 61
    number EPC1
    put 32
    put 86
    put 61
    number EXCVADDR
    put 32
    put 83
    put 80
    put 61
    mov a7,a14
    call0 .Lhex
    put 32
    put 82
    put 65
    put 61
    mov a7,a15
    call0 .Lhex
    put 10
    movi a4,1
    memw
    s32i a4,a3,4
    memw
    rsr a8,CCOUNT
.Lwait:
    rsr a9,CCOUNT
    sub a9,a9,a8
    bltu a9,a12,.Lwait
    put 70
    put 32
    put 68
    put 61
    number DEPC
    put 32
    put 80
    put 83
    put 61
    number PS
    put 32
    put 73
    put 61
    mov a7,a13
    call0 .Lhex
    put 32
    put 87
    put 61
    number WINDOWBASE
    put 32
    put 66
    put 61
    number VECBASE
    put 10
    movi a4,1
    memw
    s32i a4,a3,4
    memw
    rsr a8,CCOUNT
.Lwait2:
    rsr a9,CCOUNT
    sub a9,a9,a8
    bltu a9,a12,.Lwait2
    put 77
    put 32
    put 73
    put 61
    number EXCSAVE1
    put 32
    put 68
    put 61
    number EXCSAVE2
    put 32
    put 77
    put 61
    number EXCSAVE3
    put 32
    put 67
    put 61
    number EXCSAVE4
    put 32
    put 66
    put 61
    number EXCSAVE5
    put 10
    movi a4,1
    memw
    s32i a4,a3,4
    memw
    rsr a8,CCOUNT
.Lwait3:
    rsr a9,CCOUNT
    sub a9,a9,a8
    bltu a9,a12,.Lwait3
    j .Lreport
.align 4
.Lhex:
    mov a10,a0
    movi a6,8
.Lnibble:
    extui a4,a7,28,4
    blti a4,10,.Ldigit
    addi a4,a4,7
.Ldigit:
    addi a4,a4,48
    call0 .Lbyte
    slli a7,a7,4
    addi a6,a6,-1
    bnez a6,.Lnibble
    jx a10
.align 4
.Lbyte:
    movi a11,2000
.Lpoll:
    memw
    l32i a5,a3,4
    bbsi a5,1,.Lsend
    addi a11,a11,-1
    bnez a11,.Lpoll
    ret
.Lsend:
    memw
    s32i a4,a3,0
    memw
    ret
.align 4
.end no-transform
.Lps:     .word 0x40020
.Lbase:   .word device_vectors
.Lstack:  .word __stack_top
.Lbss:    .word __bss_start
.Lend:    .word __bss_end
.Lmain:   .word device_main
.Ldesc:   .word 0x3c000020
/* ROM API, ESP32-S3 esp-rom-sys 0.1.5. Match the supplied HAL cache
 * defaults. The MMU is configured by the loader and left unchanged. */
.Licfg:   .word 0x40001a1c
.Ldsus:   .word 0x400018b4
.Ldcfg:   .word 0x40001a28
.Ldres:   .word 0x400018c0
.Lisize:  .word 32768
.Ldsize:  .word 65536
.Lmmu:    .word 0x600c50a0
.Licache: .word 0x600c4060
.global device_entry
.type device_entry,@function
device_entry:
    movi a2, 0
    wsr a2, INTENABLE
    movi a3, 0x10
    wsr a3, PS
    rsync
    movi a3, 1
    wsr a3, WINDOWSTART
    wsr a3, CPENABLE
    wsr a2, WINDOWBASE
    rsync
    l32r a2, .Lbase
    wsr a2, VECBASE
    l32r a1, .Lstack
    /* Bottom-most call8 window must itself have a valid spill area. */
    mov a3, a1
    addi a1, a1, -64
    addi a4, a1, -16
    s32i a3, a4, 4
    movi a0, 0
    l32r a2, .Lbss
    l32r a3, .Lend
.Lclear:
    bgeu a2, a3, .Ldone
    s32i a0, a2, 0
    addi a2, a2, 4
    j .Lclear
.Ldone:
    l32r a2, .Lps
    wsr a2, PS
    rsync
    /* All calls execute entirely from ROM/IRAM using the windowed ABI,
     * valid SRAM stack and active spill/fill vectors. No SPI clock changes. */
    l32r a8,.Licfg
    l32r a10,.Lisize
    movi a11,8
    movi a12,32
    callx8 a8
    l32r a8,.Ldsus
    callx8 a8
    l32r a8,.Ldcfg
    l32r a10,.Ldsize
    movi a11,8
    movi a12,32
    callx8 a8
    l32r a8,.Ldres
    movi a10,0
    callx8 a8
    memw
    isync
    l32r a2,.Lmmu
    l32i a4,a2,0
    wsr a4,EXCSAVE3
    l32r a2,.Licache
    l32i a4,a2,0
    wsr a4,EXCSAVE4
    l32i a4,a2,4
    wsr a4,EXCSAVE5
    /* Capture both mapped words before the first instruction fetch. These
     * spare exception-save registers survive into our stackless handler. */
    wsr a0, EXCSAVE1
    wsr a0, EXCSAVE2
    l32r a8, .Lmain
    l32r a9, .Ldesc
    l32i a6, a9, 0
    wsr a6, EXCSAVE2
    l32i a7, a8, 0
    wsr a7, EXCSAVE1
    rsync
    /* Actual instruction fetch is authoritative for IROM. */
    callx8 a8
    j .Lfault
.size device_entry,.-device_entry

/* Fixed fields of the 256-byte ESP app descriptor. ELF hash filled by esptool. */
.section .appdesc,"a",@progbits
    .long 0xabcd5432,0,0,0
    .asciz "1.0.3-blood"
.org 48
    .asciz "bj-blood-sticks3"
.org 80
    .asciz "00:00:00"
.org 96
    .asciz "1970-01-01"
.org 112
    .asciz "0.0.0"
.org 176
    .short 0,0xffff
    .byte 16
.org 256
.section .bank,"a",@progbits
.global device_bank
.global device_bank_end
device_bank:
    .incbin "device_bank.bin"
device_bank_end:
