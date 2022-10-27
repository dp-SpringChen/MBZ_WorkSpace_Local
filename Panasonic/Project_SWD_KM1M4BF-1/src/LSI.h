/*
 * LSI.h
 *
 *  Created on: 2022¦~9¤ë21¤é
 *      Author: Spring.Chen
 */

#ifndef SRC_LSI_H_
#define SRC_LSI_H_

// Define Panasonic LSI Parameters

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

#define WBUSY_MASK 	(0x1)

#endif /* SRC_LSI_H_ */
