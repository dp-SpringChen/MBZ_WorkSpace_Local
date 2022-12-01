/*
 * LSI.h
 *
 *  Created on: 2022¦~9¤ë21¤é
 *      Author: Spring.Chen
 */

#ifndef SRC_LSI_H_
#define SRC_LSI_H_

// Define Panasonic LSI Parameters

#define KEYCODE_SIZE	(4)
u32 g_Keycode[KEYCODE_SIZE];

enum FlashMemoryControlReg {
	FIFEWEN 	= (0x4001C000),	// 0x9200 		(16-bit)
	FIFWCNT 	= (0x4001C004),	// 0x00			(8-bit)
	FIFMON 		= (0x4001C008),	// 0x0700 		(16-bit)
	FIPEADR 	= (0x4001C00C),	// 0xfffffff8	(32-bit)
	FIWDATA0 	= (0x4001C010),	// 0xffffffff	(32-/16-/8-bit)
	FIWDATA1 	= (0x4001C014),	// 0xffffffff	(32-/16-/8-bit)
	FIFEWERR	= (0x4001C064), // 0x00			(8-bit)
	FISPROSTR	= (0x4001C018),	// 0x00000000	(32-bit)
	FISPROEND	= (0x4001C01C), // 0x00000000	(32-bit)
	FIHPRO0STRI	= (0x4001C020),	// I-Flash HW Protection 0 Start Address
	FIHPRO0ENDI	= (0x4001C024),	// I-Flash HW Protection 0 End Address
	FIHPRO1STRI	= (0x4001C028),	// I-Flash HW Protection 0 Start Address
	FIHPRO1ENDI	= (0x4001C02C),	// I-Flash HW Protection 0 End Address
	FIHPRO0STRD	= (0x4001C030),	// D-Flash HW Protection 0 Start Address
	FIHPRO0ENDD	= (0x4001C034),	// D-Flash HW Protection 0 End Address
	FIHPRO1STRD	= (0x4001C038),	// D-Flash HW Protection 0 Start Address
	FIHPRO1ENDD	= (0x4001C03C),	// D-Flash HW Protection 0 End Address
	FIPSWAP		= (0x4001C0E0)	// 0x1E01 Program Area Swap Switching Register (16-bits)
};

enum FlashOption{
	PSWAPSIZE 	= (0x0003FFC0),	// 264KB (8-bits)
	BSWAPSIZE 	= (0x0003FFC2),	// 264KB (8-bits)
	FLOP_WDT	= (0x0003FFC8),
	KEYCODE0	= (0x0003FFD0), // Security Key (32-bit)
	KEYCODE1	= (0x0003FFD4), // Security Key (32-bit)
	KEYCODE2	= (0x0003FFD8), // Security Key	(32-bit)
	KEYCODE3	= (0x0003FFDC), // Security Key (32-bit)
	FHW0STRI	= (0x0003FFE0),
	FHW0ENDI	= (0x0003FFE4),
	FHW1STRI	= (0x0003FFE8),
	FHW1ENDI	= (0x0003FFEC),
	PSWAPOPT	= (0x00020FF8),
	BSWAPOPT	= (0x00021FF8),
	FHW0STRD	= (0x10801FE0),
	FHW0ENDD	= (0x10801FE4),
	FHW1STRD	= (0x10801FE8),
	FHW1ENDD	= (0x10801FEC)
};

enum SystemSettings{
	CHIPRSTCTR 	= (0x40002000),	// 264KB (8-bits)
	CHIPRSTFLG	= (0x40002010), // Security Key (32-bit)
	CHIPRSTCLR	= (0x40002020) // Security Key (32-bit)
};

enum KEYCODE_UnLockAddr{
	KEYCODE0_ADDR	= (0xF0102000), // Security Key (32-bit)
	KEYCODE1_ADDR	= (0xF0102004), // Security Key (32-bit)
	KEYCODE2_ADDR	= (0xF0102008), // Security Key	(32-bit)
	KEYCODE3_ADDR	= (0xF010200C), // Security Key (32-bit)
};

#define WDTCLR 	(0x40004008)	// Watchdog Timer Clear Register

// CPUID:
// bit [31:24]: 0x41 = ARM
// bit [23:20]: variant number
// bit [19:16]: 0xF
// bit[15:14]: b11= Cortex Family
// bit[13:12]: b00 = version
// bit[11:10]: b00 = reserved
// bit[9:8]: b10 = M(v7-M)
// bit[7:4]: b0011 = Cortex-M3. Family member
// bit [3:0]: revision numer

enum ARM_CPU_Info{
	SYST_CSR 	= 	(0xE000E010),	// RW 0x00000000 SysTick Control and Status Register
	SYST_RVR	=	(0xE000E014),	// RW Unknown SysTick Reload Value Register
	SYST_CVR	= 	(0xE000E018),	// RW Unknown SysTick Current Value Register
	SYST_CALIB	= 	(0xE000E01C),	// RO -a SysTick Calibration Value Register
	CPUID	= 	(0xE000ED00),	// RO 0x411FC271 CPUID Base Register on page 3-8
	ICSR	= 	(0xE000ED04),	// RW or RO 0x00000000 Interrupt Control and State Register
	VTOR	= 	(0xE000ED08),	// RW -b Vector Table Offset Register
	AIRCR	= 	(0xE000ED0C),	// RW 0xFA050000/c Application Interrupt and Reset Control Register
	SCR		= 	(0xE000ED10),	// RW 0x00000000 System Control Register
	CCR		= 	(0xE000ED14)	// RWd 0x00040200 Configuration and Control Register
};

#define WBUSY_MASK 	(0x1)

#endif /* SRC_LSI_H_ */

