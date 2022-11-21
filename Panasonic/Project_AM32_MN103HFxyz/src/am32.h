/*
 * am32.h
 *
 *  Created on: 2022¦~3¤ë18¤é
 *      Author: Spring Chen
 */

#ifndef SRC_AM32_H_
#define SRC_AM32_H_

//#define GPIO  (Switch to Buslayer to GPIO mode for debug)

#include "xil_types.h"

struct BYTE_4BITS
{
	u8 Lower:4;
	u8 Upper:4;
};

typedef union BYTE_ST
{
	u8 all;
	struct BYTE_4BITS bits;
} uBYTE;

struct WORD_BYTES
{
	u8 Byte0:8;
	u8 Byte1:8;
};

typedef union WORD_ST
{
	u16 All;
	struct WORD_BYTES bytes;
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

// Waveform of Packet, AM32-4 Serial Programmer Interface Specification
// Memory writing/reading to the internal RAM of the AM32 microcontroller
// from the programmer and reading from the flash memory in 32-bit units.
// "Write to register" and "read from register" indicate¡B
// "NotSame-Write-WithoutACK" and "NotSame-Read-WithoutACK" of DWire32A
// communication unless otherwise specified.

typedef struct NotSame_BIT	// 12-bit
{
	u32 START:1;
	u32 SAME:1;
	u32 READ:1;
	u32	ADDR8:8;
	u32 Dummy1:1;
};

union NotSame_ST
{
	u32 all;
	struct NotSame_BIT bit;
} g_NoSame;

typedef struct Same_BIT		// 4-bit
{
	u32 START:1;
	u32 SAME:1;
	u32 READ:1;
	u32 Dummy1:1;
};

typedef struct WithACK_BIT	// 3-bit
{
	u32 ACK0:1;
	u32 ACK1:1;
	u32 Dummy3:1;
};

typedef struct NotSame_ReadWrite_WithoutACK
{
	struct NotSame_BIT bit;
	u32	Data32;
	u32 Dummy2:1;
	u32	bitCnt;
};
struct NotSame_ReadWrite_WithoutACK g_NS_WOACK;
// g_NS_WOACK.bitCnt=45;

typedef struct Same_ReadWrite_WithoutACK
{
	struct Same_BIT bit;
	u32	Data32;
	u32 Dummy2;
	u32	BitCnt;
};
struct Same_ReadWrite_WithoutACK g_S_WOACK;
// g_S_WOACK.bitCnt=37;

typedef struct NotSame_ReadWrite_WithACK
{
	struct NotSame_BIT bit0;
	u32	Data32;
	u32 Dummy2;
	struct WithACK_BIT bit1;
	u32	BitCnt;
};
struct NotSame_ReadWrite_WithACK g_NS_WACK;
// g_NS_WACK.bitCnt=47;

typedef struct Same_ReadWrite_WithACK
{
	struct Same_BIT bit0;;
	u32	Data32;
	u32 Dummy2;
	struct WithACK_BIT bit1;
	u32	BitCnt;
};
struct Same_ReadWrite_WithACK g_S_WACK;
// g_S_WACK.bitCnt=40;

#define WithACK 	(1)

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
enum eCLK_SPEED
{
//	BR_9600HZ 		= 0x00010A2B,  // tick = 13.02us (104.167us) for 9600 baud rate
//	BR_14400HZ 		= 0x000106C7,  // tick = 17.36us (69.444us) for 14400 baud rate
//	BR_19200HZ 		= 0x00010515,  // tick = 26.041us (52.083us) for 19200 baud rate
//	BR_38400HZ 		= 0x0001028A,  // tick = 6.51us (26.041us) for 38400 baud rate
//	BR_56000HZ 		= 0x000101BD,  // tick = 4.464us (17.857us) for 56000 baud rate
//	BR_57600HZ 		= 0x000101B1,  // tick = 4.34us (17.36us) for 57600 baud rate
	BR_115200HZ 	= 0x000100D8,  // tick = 2.17us (8.68us) for 115200 baud rate
//	BR_128000HZ 	= 0x000100C2,  // tick = 1.95us (7.8125us) for 128000 baud rate
//	BR_256000HZ 	= 0x00010061,  // tick = 0.976us (3.906us) for 256000 baud rate
//	BR_460800HZ		= 0x00010035,  // tick = 542ns (2.17us) for 460800 baud rate
	BR_512000HZ 	= 0x00010030,  // tick = 488ns (1.953us) for 512000 baud rate
//	BR_750000HZ 	= 0x00010020,  // tick = 333ns (1.33us) for 750000 baud rate
//	BR_921600HZ   	= 0x0001001A,  // tick = 270ns (1.085us) for 921600 baud rate
	BR_1500000HZ  	= 0x00010010,  // tick = 170ns (~666.7ns) for 1500000 baud rate
	BR_5000000HZ  	= 0x00010004,  // tick = 50ns (200ns) for 5000000 baud rate
	BR_TEST		  	= 0x00010004,  // tick = 50ns (200ns) for 5000000 baud rate
	BR_MAX		  	= 0x00010001   //
};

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


// IO0~IO7
#define AM32_SDATA 			4		// IO5
#define AM32_SCLK			5		// IO6
#define AM32_NRST			6		// IO7
#define AM32_SDATA_MSK 		0x10	// IO5

// IOx 	00: no function
// 		01: SCK
// 		10: SD0
// 		11: SD1
// [11] MSB(0)/LSB(1) [11]: LSB
// [10] SDO_1 OD(0)/PP(1) Output
// [9]  SDO_0 OD(0)/PP(1) Output
// [8]  SCK OD(0)/PP(1) Output
// [7:4] Input Select (IO0=0)
// [3:2] Input Shift position (tick)
// [1:0] Clock mode (tick)
// [IO8][IO7][IO6][IO5] 0000 0000- 0000 [LSB][SD1][SD0][CLK] [IN]  [IN_t][OUT_t]
// [00] [00] [SCK][SD0] 0000 0000- 0000 [LSB][--] [PP] [PP]  [0]   [tick2][HLLH]
// [00] [00] [01] [10]  0000 0000- 0000 [1]  [1]  [1]  [1]   [0000][10]   [11]
#define AM32_BSW0_SEND_MODE		(0x06000F0B) //B)	// SDATA: Output
// [00] [00] [SCK][00]  0000 0000- 0000 [LSB][--] [PP] [PP]  [IO4] [tick2][HLLH]
// [00] [00] [01] [00]  0000 0000- 0000 [1]  [1]  [0]  [1]   [0100][10]   [11]
#define AM32_BSW0_READ_MODE		(0x04000F4B) //B)	// SDATA: Input

#define AM32_RD		(1)
#define AM32_WR		(0)

//#define MAX_BUFFER 	512 	// =0x200
//#define MAX_BUFFER 	256 	// 0x200=0x100*2-bytes
//uWORD prog_Buf[MAX_BUFFER];
//u16 prog_Buf[MAX_BUFFER];
//u16 prog_Bufr[MAX_BUFFER];

#define UNLOCK 	0
#define LOCK 	1

uDWORD opStartAddress, opLength;
u32 g_uiStartAddress, g_uiLength, g_uiParameter, g_usPartitionIndex, g_cmd;
u32 g_SecurityState;

// Debug parameters
// static u32 g_data32, g_result, g_result1, g_result2; // debug
u32 g_databuf[20]; // debug

#define WBUSY_MASK	(0x00000001)

#define SET_BAUDRATE(br) REG_BUSLAYER_BSW0_TICK=br

void BusLayer_Run(void);
void GPIO_Initialize(void);
void AM32IO_Initialize(void);
void ModeTrasition_INIT(void);
void AM32_GPIO_Initialize(void);
void DummyBits(u8 cnt);
void io_Send_NoSame_PK(u8 flag, u8 ir);
void io_Send_Data_PK(u32 data32, u8 flag);
u32 io_Read_data_PK(u8 flag);
void SetAuthCode(void);
u32 AuthCheck(void);
void InsertTrap(void);
u32 Chk_AM32_Ready(void);
void Set_ReadFlash(u32 addr32);
u32 Read_FlashData(void);
void SendIR_Data(u8 Ir8, u32 Data32);
void SendIR_Data_wACK(u8 Ir8, u32 Data32);
u32 ReadIR_Data(u8 Ir8);
u32 ReadIR_Data_wACK(u8 Ir8);
u32 ReadReg(u32 addr);
void SendReg(u32 addr, u32 data32);
void ProcessBar(u32 AddrIndex);
void Get_OpPara(void);
u32 ReadOp(void);
u32 ProgramOp(void);
u32 EraseFlash(void);
u32 EraseOp(void);
u32 unlock_op(void);
void getKeycode(void);

#endif /* SRC_AM32_H_ */

