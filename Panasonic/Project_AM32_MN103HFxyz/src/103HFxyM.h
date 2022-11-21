/*
 * 103HFxyM.h
 *
 * Vender: Nuvoton
 * Support chip KM103HFxyz Family
 *  KM103HFxyz ( x=D, y=4,5,6,7,8 z=N,M,K )
 *
 * 	KM103HFD4,  64-pin, TQFP
 * 	KM103HFD5,  80-pin, TQFP
 * 	KM103HFD6, 100-pin, LQFP
 * 	KM103HFD7, 128-pin, LQFP
 * 	KM103HFD8, 144-pin, LQFP
 *
 *  Created on: 2022¦~3¤ë18¤é
 *      Author: Spring.Chen
 */

#ifndef SRC_103HFXYM_H_
#define SRC_103HFXYM_H_

#include "xil_types.h"

// NuVoton KM103HFD Series
// Panasonic MN103HFD Series

#define KEYCODE_SIZE	(4)
u32 g_Keycode[KEYCODE_SIZE];

// Registers
enum IR_REG {
	INNER		= (0x01),		// Write 0x0e000000, Read as 0x0e0e0e0e
	OCDCW 		= (0x02),		// Write, On-chip debug control
	OCDCR		= (0x03),		// Read, On-chip debug control
	RACSR		= (0x04),		// Read, Register access state
	OCDSR		= (0x05),		// Read, On-chip debug state
	RACRST		= (0X06),		// Write, Register access state reset
	SVCCW		= (0X10),		// Write, DebugDMA command
	SVCCR 		= (0X11),		// Read, DebugDMA command
	SVCOP1W		= (0X12),		// Write, DebugDMA operand 1
	SVCOP1R		= (0X13),		// Read, DebugDMA operand 1
	SVCOP2WR 	= (0X14),		// Write, DebugDMA operand 2
	SVCOP2FWR 	= (0X15),		// Write, DebugDMA operand 2 (with completion flag)
	SVCOP2FIWR	= (0X16),		// Write, DebugDMA operand 2 (with completion flag and operand 1 increment)
	SVCOP2R		= (0X17),		// Read, DebugDMA operand 2
	SVCOP2FR	= (0X18),		// Read, DebugDMA operand 2 (with completion flag)
	SVCOUTR		= (0X19),		// Read, DebugDMA output
	SVCOUTFRIR	= (0X1A),		// Read, DebugDMA output (with completion flag and operand 1increment)
	SVCOUTFR	= (0x1B),		// Read, DebugDMA output (completion flag)
	HDPC		= (0x1E),		// Read, PC saving
	CPUREV		= (0x40),		// Read, CPU revision
	IDCODE		= (0xFE)		// Read, ID code
};

enum MEM_REG {
	FLOP_WDT2_MAIN		= (0x40000050),
	FLOP_WDT2_BOOT_8KB	= (0x40061050),
	FLOP_WDT2_BOOT_12KB	= (0x40060050),
	BSWAPSIZE			= (0x40063FC2),
	PSWAPSIZE			= (0x40063FC0),
	KEYCODE0			= (0x40063FD0),
	KEYCODE1			= (0x40063FD4),
	KEYCODE2			= (0x40063FD8),
	KEYCODE3			= (0x40063FDC),
	FHW0STRI			= (0x40063FE0),
	FHW0ENDI			= (0x40063FE4),
	FHW1STRI			= (0x40063FE8),
	FHW1ENDI			= (0x40063FEC),
	PSWAPOPT			= (0x40064FF8),
	BSWAPOPT			= (0x40065FF8),
	FHW0STRD			= (0x1100FFE0),
	FHW0ENDD			= (0x1100FFE4),
	FHW1STRD			= (0x1100FFE8),
	FHW1ENDD			= (0x1100FFEC)
};

struct OCDCW_OCDCR_BITS 	// 0x02, 0x03
{
	u32 rsv1:4;
	u32 CPUMOD:2; 	// bit[5:4]
	u32	rsv2:26;
} g_OCDCW, g_OCDCR;

struct RACSR_BITS	// 0x04
{
	u8 RACDONE:1;
	u8 rsv1:7;
} g_RACSR;

// Shows the cause of a system error
// "1" is set to the bit corresponding to the cause of the system interrupt
// if any of the flags is set to "1", the user program cannot be executed.
// These flags are cleared by resetting.
struct SVCFCT_BITS
{
	u16	rsv1:2;
	u16	MISSA:1;		// bit-18: Misalignment access error
	u16 UNIMP:1;		// bit-19: Unimplemented instruction error
	u16 PIEXE:1;		// bit-20: Unimplemented instruction error
	u16 MEMERR:1;		// bit-21: Invalid memory access error
	u16 rsv2:3;
	u16 UNIMPEX:1;		// bit-25: Unimplemented extended instruction error
	u16 rsv3:6;
};

struct OCDSR_BITS 	// 0x05
{
	u32 SVCDONE:1;  // [0]: Indicates the processing status of DebugDMA
					// 0 : DebugDMA in progress
	 	 	 	 	// 1 : DebugDMA completed
					// Used in accessing without acknowledge flag.
	u32 rsv1:6;
	u32 ML:1; 		// [7]: Shows monitor level:
					// 0 : User program is running (Initial value when starting in normal mode)
					// 1 : Monitor level (Initial value when starting in debug mode)
					// Initial value is decided with pin-drive described Mode Transition
					// 		and Checking the Communication State.
					// If a system error is detected while executing the user program in debug mode,
					//      the CPU suspends the user program execution, transitions to the monitor level,
					// 		and this flag (OCDS.ML) is set to "1".
	u32	rsv2:8;
	struct SVCFCT_BITS SVCFCT;
} g_OCDSR;

u32 g_RACRST; 		// 0x06

// NUM:
// 0x1E : 4-byte memory write
// 0x1F : 4-byte memory read
// 0x80 : User program restart
// 0x9E 4-byte memory write during program execution
// 0x9F 4-byte memory read during program execution
// Others : Reserved
// Sets the DebugDMA operation contents (data size, write/read specifying, and user program restart)
struct SVCCW_SVCCR_BITS 	// 0x10, 0x11
{
	u32 rsv1:8;
	u32 WEN:1; 				// [8] 0:Disable; 1:Enable
	u32 rsv2:1;
	u32 ACT:1; 				// [10] 0:Disable; 1:Enable
	u32	rsv3:5;
	u32 NUM:8;				// [23:16]
	u32 rsv4:8;
} g_SVCCW, g_SVCCR;

// DebugDMA operand 1 setting register (SVCOP1W for writing, SVCOP1R for reading)
// Set the memory address to be accessed by DebugDMA.
// The DebugDMA address map is the same as the AM32 microcontroller address map.
u32 g_SVCOP1W, g_SVCOP1R;	// 0x12, 0x13

// DebugDMA operand 2 setting register (SVCOP2WR for writing, SVCOP2R for reading)
// If the DebugDMA command number is memory write while the saved resource control mechanism activation
// 		(SVCCW.act/SVCCR.act) is disabled, by writing to the DebugDMA command number 2 register DebugDMA
//		(memory write) is executed.
// In addition, when the activation of the control mechanism of the saved resource (PC) is enabled, an arbitrary
// 		value written by the CPU to the PC is written to this register
u32 g_SVCOP2WR, g_SVCOP2R;	// 0x14, 0x17

// DebugDMA operand setting register (SVCOP2FWR for writing, SVCOP2FR for reading)
// 		With DebugDMA completion flag by acknowledge bit
struct SVCOP2F_BITS 	// 0x15, 0x18, 0x16, 0x1A, 0x1B
{
	u32 OP2;
	u32 DONE:1;	// 1: When DebugDMA is completed;
					// 0: During DebugDMA execution
	u32 rsv1:1;
} g_SVCOP2FWR, g_SVCOP2FR, g_SVCOP2FIWR, g_SVCOUTFRIR, g_SVCOUTFR;

// The output data of DebugDMA is stored.
u32 g_SVCOUTR; 	// 0x19

// Area for storing the value of the program counter (PC)
u32 g_HDPC;		// 0x1E

struct CPUREV_BITS 	// 0x40
{
	u32 CPUGEN:4; 	// 0b1100 : AM32-4, Others : Reserved
	u32 rsv4:28;
} g_CPUREV;

struct IDCODE_BITS 	// 0xFE
{
	u32 idcode:12;  // [11:1] MID: the ID of manufacturer
					// [0]: Fixed bit = 1
	u32 rsv4:20;
} g_IDCODE;

static u8 g_AuthIR[128]=
{
	0x3c, 0x1b, 0x4a, 0x33, 0x13, 0x17, 0x1d, 0x11,
	0x0d, 0x29, 0x0c, 0x1c, 0x51, 0x28, 0x5d, 0x0e,
	0x5c, 0x60, 0x4f, 0x43, 0x6d, 0x71, 0x02, 0x52,
	0x3d, 0x63, 0x6e, 0x56, 0x75, 0x5f, 0x65, 0x3a,
	0x08, 0x36, 0x10, 0x2b, 0x7b, 0x54, 0x2d, 0x3c,
	0x7c, 0x45, 0x66, 0x38, 0x04, 0x7e, 0x23, 0x69,
	0x6f, 0x2e, 0x47, 0x26, 0x40, 0x4c, 0x62, 0x32,
	0x7f, 0x16, 0x25, 0x48, 0x5a, 0x0f, 0x2a, 0x76,
	0x7a, 0x73, 0x58, 0x06, 0x44, 0x03, 0x53, 0x3c,
	0x67, 0x5e, 0x78, 0x3c, 0x61, 0x05, 0x30, 0x49,
	0x1a, 0x72, 0x4d, 0x42, 0x22, 0x64, 0x21, 0x57,
	0x18, 0x1e, 0x3b, 0x12, 0x27, 0x0b, 0x77, 0x46,
	0x4b, 0x15, 0x50, 0x2c, 0x39, 0x34, 0x6b, 0x6a,
	0x1f, 0x3e, 0x07, 0x68, 0x74, 0x7d, 0x59, 0x0a,
	0x79, 0x5b, 0x31, 0x35, 0x70, 0x37, 0x3f, 0x24,
	0x2f, 0x41, 0x6c, 0x14, 0x4e, 0x3c, 0x09, 0x19
};

static u8 gAuthBitPos[]=
{
	31, 26, 25, 28, 30, 24, 29, 27,
	29, 31, 25, 24, 26, 28, 27, 30,
	27, 25, 30, 31, 26, 24, 29, 28,
	30, 29, 31, 24, 27, 28, 25, 26,
	25, 28, 30, 26, 31, 27, 29, 24,
	27, 26, 28, 30, 31, 25, 29, 24,
	24, 25, 31, 26, 27, 28, 30, 29,
	27, 29, 28, 25, 24, 30, 26, 31,
	30, 28, 24, 31, 27, 25, 29, 26,
	27, 25, 29, 24, 28, 30, 26, 31,
	29, 28, 31, 26, 30, 25, 27, 24,
	28, 27, 30, 24, 26, 25, 29, 31,
	31, 28, 26, 25, 27, 24, 29, 30,
	24, 29, 27, 30, 28, 25, 31, 26,
	30, 25, 29, 26, 31, 28, 27, 24,
	24, 30, 25, 29, 31, 28, 27, 26
};

enum FlashMemoryControlReg {
	FIFEWEN 	= (0x1000F000),	// 0x9200
	FIFWCNT 	= (0x1000F004),	// 0x0
	FIFMON 		= (0x1000F008),	// 0x600
	FIPEADR 	= (0x1000F00C),	// 0xfffffff8
	FIWDATA0 	= (0x1000F010),	// 0xffffffff
	FIWDATA1 	= (0x1000F014),	// 0xffffffff
	FISPROSTR	= (0x1000F018),
	FISPROEND	= (0x1000F01C),
	FIHPRO0STRI	= (0x1000F020),	// I-Flash HW Protection 0 Start Address
	FIHPRO0ENDI	= (0x1000F024),	// I-Flash HW Protection 0 End Address
	FIHPRO1STRI	= (0x1000F028),	// I-Flash HW Protection 0 Start Address
	FIHPRO1ENDI	= (0x1000F02C),	// I-Flash HW Protection 0 End Address
	FIHPRO0STRD	= (0x1000F030),	// I-Flash HW Protection 0 Start Address
	FIHPRO0ENDD	= (0x1000F034),	// I-Flash HW Protection 0 End Address
	FIHPRO1STRD	= (0x1000F038),	// I-Flash HW Protection 0 Start Address
	FIHPRO1ENDD	= (0x1000F03C)	// I-Flash HW Protection 0 End Address
};

/*
union IDCODE_ST
{
	struct IDCODE_BITS bit;
} g_IDCODE;
*/



#endif /* SRC_103HFXYM_H_ */
