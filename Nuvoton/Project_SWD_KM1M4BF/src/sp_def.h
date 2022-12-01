/*
 * sp_def.h
 *
 *  Created on: 2022¦~5¤ë12¤é
 *      Author: Spring.Chen
 */

#ifndef SRC_SP_DEF_H_
#define SRC_SP_DEF_H_

#include "xil_types.h"
#include "swd.h"

struct BYTE_4BITS
{
	u8 Lower:4;
	u8 Upper:4;
};

typedef union BYTE_ST
{
	u8 All;
	struct BYTE_4BITS Bits;
} uBYTE;

struct WORD_BYTES
{
	u8 Byte0:8;
	u8 Byte1:8;
};

typedef union WORD_ST
{
	u16 All;
	struct WORD_BYTES Bytes;
} uWORD;

struct DWORD_WORDS
{
	u16 Word0;
	u16 Word1;
};

struct DWROD_BYTES
{
	u8 Byte0;
	u8 Byte1;
	u8 Byte2;
	u8 Byte3;
};

typedef union DWORD_ST
{
	u32 All;
	struct DWORD_WORDS Words;
	struct DWROD_BYTES Bytes;
} uDWORD;

//#define g_FAIL 		(1)
//#define g_SUCCESS	(0)
//#define WithACK 	(1)

// REG_BUSLAYER_BSW0_TICK
/*
#define BR_9600 	0x00010A2B;  // tick = 13.02us for 9600=  104.167us  baud rate
#define BR_14400 	0x000106C7;  // tick = 17.36us for 14400=  69.444us  baud rate
#define BR_19200 	0x00010515;  // tick = 26.041us for 19200=  52.083us  baud rate
#define BR_38400 	0x0001028A;  // tick = 6.51us for 38400=  26.041us  baud rate
#define BR_56000 	0x000101BD;  // tick = 4.464us for 56000=  17.857us  baud rate
#define BR_57600 	0x000101B1;  // tick = 4.34us for 57600=  17.36us  baud rate
#define BR_115200 	0x000100D8;  // tick = 2.17us for 115200=  8.68us  baud rate
#define BR_128000 	0x000100C2;  // tick = 1.95us for 128000=  7.8125us  baud rate
#define BR_256000 	0x00010061;  // tick = 0.976us for 256000=  3.906us  baud rate
#define BR_460800	0x00010035;  // tick = 542ns for 460800=  2.17us  baud rate
#define BR_512000 	0x00010030;  // tick = 488ns for 512000=  1.953us  baud rate
#define BR_750000 	0x00010020;  // tick = 333ns for 750000=  1.33us  baud rate
#define BR_921600   0x0001001A;  // tick = 270ns for 921600 = 1.085us  baud rate
#define BR_1500000  0x00010010;  // tick = 170ns (~166.7ns) for 1500000 = 666.7ns baud rate
#define BR_1x00000  0x00010004;  // tick = 500ns; 5MHz
#define BR_5000000  0x00010004;  // tick = 500ns; 5MHz
*/
// REG_BUSLAYER_BSW0_TICK
/* 	=== Formula:
	One Tick = 10ns
	One Cycle Time = 4* Ticks
	Frequency = 1/ Cycle Time
	Ex.: 1MHz
	One Cycle Time = 1us
	One Tick = 250ns
	TickNum = (250ns/ 10ns)-1 = 24 = 0x18
 */
enum eCLK_SPEED
{
//	BR_9600HZ 		= 0x00010A2B,   // tick = 13.02us (104.167us) for 9600 baud rate
//	BR_14400HZ 		= 0x000106C7,   // tick = 17.36us (69.444us) for 14400 baud rate
//	BR_19200HZ 		= 0x00010515,   // tick = 26.041us (52.083us) for 19200 baud rate
//	BR_38400HZ 		= 0x0001028A,   // tick = 6.51us (26.041us) for 38400 baud rate
//	BR_56000HZ 		= 0x000101BD,   // tick = 4.464us (17.857us) for 56000 baud rate
	BR_57600HZ 		= 0x000101B1,   // tick = 4.34us (17.36us) for 57600 baud rate
	BR_115200HZ 	= 0x000100D8,   // tick = 2.17us (8.68us) for 115200 baud rate
//	BR_128000HZ 	= 0x000100C2,   // tick = 1.95us (7.8125us) for 128000 baud rate
	BR_256000HZ 	= 0x00010061,   // tick = 0.976us (3.906us) for 256000 baud rate
//	BR_460800HZ		= 0x00010035,   // tick = 542ns (2.17us) for 460800 baud rate
//	BR_512000HZ 	= 0x00010030,   // tick = 488ns (1.953us) for 512000 baud rate
//	BR_750000HZ 	= 0x00010020,   // tick = 333ns (1.33us) for 750000 baud rate
//	BR_921600HZ   	= 0x0001001A,   // tick = 270ns (1.085us) for 921600 baud rate
//	BR_1500000HZ  	= 0x00010010,   // tick = 170ns (~666.7ns) for 1500000 baud rate
//	BR_5000000HZ  	= 0x00010004,   // tick = 50ns (50ns*4=200ns) for 5000000 baud rate
//	BR_100000HZ		= 0x000100F9,	// tick = 2.5us (2.5us*4=10u) for 400KHz
	BR_400KHZ		= 0x0001003D,	// tick = 620ns (625ns*4=2.48u) for 400KHz
	BR_1MHZ			= 0x00010018,	// tick = 250ns (250*4=1us) for 1MHz
	BR_1M5Z 		= 0x00010010, 	// tick = 170ns (170*4=680ns) for 1.47Mhz
	BR_2MHZ			= 0x0001000C,	// tick = 130ns (130*4=520ns) for 1.92MHz
	BR_2M5HZ		= 0x00010009,   // tick = 100ns (400ns) for 5MHz
	BR_2M8HZ		= 0x00010008,   // tick = 90ns (360ns) for 5MHz
	BR_5MHZ		  	= 0x00010004,   // tick = 50ns (200ns) for 5MHz
//	BR_MAX		  	= 0x00010000    // tick = 10ns (40ns) for 25MHz
};

/*
static u32 gBitMask[] =
{
	0x1, 0x2, 0x4, 0x8,
	0x10, 0x20, 0x40, 0x80,
	0x100, 0x200, 0x400, 0x800,
	0x1000, 0x2000, 0x4000, 0x8000,
	0x10000, 0x20000, 0x40000, 0x80000,
	0x100000, 0x200000, 0x400000, 0x800000,
	0x1000000, 0x2000000, 0x4000000, 0x8000000,
	0x10000000, 0x20000000, 0x40000000, 0x80000000,
};
*/

#define SET_BAUDRATE(br) REG_BUSLAYER_BSW0_TICK=br

#endif /* SRC_SP_DEF_H_ */
