#ifndef _IC_FUNCTION_H
#define _IC_FUNCTION_H

#include "sp_def.h"

typedef int (*PFUNC_PROCESS)(unsigned short sram[16]);
#define PROCESS_DECLARE(name)	name(unsigned short sram[16])

typedef struct __st_ic_func{
	PFUNC_PROCESS operaion;
}IC_FUNC;

static unsigned char g_EnKeepRun = 0;

// REVISION, bits[31:28]
// 	- Revision code.
//	  The meaning of this field is IMPLEMENTATION DEFINED
// PARTNO, bits[27:20]
//	- Part Number for the DP.
// 	  This value is provided by the designer of the DP and must not be changed.
// Bits[19:17]
//	- Reserved, RES0.
// MIN, bit[16]
// 	- MINDP functions implemented:
//		- 0b0 Transaction counter, Pushed-verify, and Pushed-find operations are implemented.
//		- 0b1 Transaction counter, Pushed-verify, and Pushed-find operations are not implemented.
// VERSION, bits[15:12]
//	- Version of the DP architecture implemented. Permitted values are:
//		- 0x0 Reserved. Implementations of DPv0 do not implement DPIDR.
//		- 0x1 DPv1 is implemented.
// 		- 0x2 DPv2 is implemented.
//		- All remaining values are reserved.
// DESIGNER, bits[11:1]
//	- Code that identifies the designer of the DP.
//	- This field indicates the designer of the DP and not the implementer,
//	  except where the two are the same.
//	- To obtain a number, or to see the assignment of these codes,
//	  contact JEDEC http://www.jedec.org.
//	- A JEDEC code takes the following form:
//		- A sequence of zero or more numbers, all having the value 0x7F.
//		- A following 8-bit number, that is not 0x7F, and where bit[7] is an odd parity bit.
// 	- For example, Arm Limited is assigned the code 0x7F 0x7F 0x7F 0x7F 0x3B.
//  - The encoding that is used in the DPIDR is as follows:
//	- The JEP106 continuation code, DPIDR bits[11:8],
// 		  is the number of times that 0x7F appears before the final number.
//		- For example, for Arm Limited this field is 0x4.
//	- The JEP106 identification code, IDR bits[7:1],
//		  equals bits[6:0] of the final number of the JEDEC code.
// 		- For example, for Arm Limited this field is 0x3B.
// Bit[0] RAO.

#define SWDID_M4 	(0x2BA01477)	// KM1M4BF is ARM-M4
#define SWDID_M7 	(0x0BD11477)	// KM1M7AF is ARM-M7
#define SWDID_xx 	(0x0)	//
//#define SWDID_TAIL 	(0x1477)

// ApnDP Command:
// 0xA5[10100101]: DPR-IDCODE	(0x0) : IDCODE
// 0x8d[10110001]: DPR-CSW	 	(0x4) : CTRL/STAT
// 0x95[10101001]: DPR-SELECT	(0x8) : SELECT
// 0xBD[10111101]: DPR-RDBUFF	(0xC) : DP RDBUFF

// 0x81[10000001]: DPW-ABORT	(0x0) : Abort
// 0xA9[10010101]: DPW-CSW		(0x4) : CTRL/STAT
// 0xB1[10001101]: DPW-SELECT	(0x8) : SELECT
// 0x99[10011001]: DPW-RDBUFF	(0xC) : RDBUFF

// APBANKSEL=0x0
// 0X87[11100001]: APR-CSW		(0x0) : CSW
// 0xAF[11110101]: APR-TAR		(0x4) : TAR
// 0xB7[11101101]: APR-REV		(0x8) : Reserved (APBANKSEL=0x00)
// 0x9F[11111001]: APR-DWR		(0xC) : DWR (Data Read/Write)

// 0xA3[11000101]: APW-CSW		(0x0) : Write CSW
// 0x8B[11010001]: APW-TAR		(0x4) : Write TAR (Trasfer Address)
// 0x93[11001001]: APW-REV 		(0x8) : Reserved (APBANKSEL=0x00)
// 0xBB[11011101]: APW-DWR 		(0xC) : DWR (Data Read/Write)

// APBANKSEL=0xFF
// 0xAF[11110101]: APR-CFG		(0x4) : CFG (Configuration Register)
// 0xB7[11101101]: APR-BASE		(0x8) : BASE (Debug Base Addr.)
// 0x9F[11111001]: APR-IDR		(0xC) : IDR (ID Register)

enum DAP_COMMAND
{
	DPR_IDCODE	=	0xA5, 	// (0x0) : IDCODE
	DPR_CSW	 	=	0x8D,	// (0x4) : CTRL/STAT
	DPR_SELECT	= 	0x95, 	// (0x8) : SELECT
	DPR_RDBUFF	= 	0xBD, 	// (0xC) : DP RDBUFF

	DPW_ABORT	= 	0x81, 	// (0x0) : Abort
	DPW_CSW		=	0xA9, 	// (0x4) : CTRL/STAT
	DPW_SELECT	= 	0xB1,	// (0x8) : SELECT
	DPW_RDBUFF	= 	0x99, 	// (0xC) : RDBUFF

	APR_CSW		=	0x87, 	// (0x0) : CSW
	APR_TAR		=	0xAF, 	// (0x4) : TAR
	APR_DWR		=	0x9F, 	// (0xC) : DWR (Data Read/Write)

	APW_CSW		=	0xA3,	// (0x0) : Write CSW
	APW_TAR		=	0x8B,	// (0x4) : Write TAR (Trasfer Address)
	APW_DWR 	=	0xBB,	// (0xC) : DWR (Data Read/Write)

	APR_CFG		=	0xAF, 	// (0x4) : CFG (Configuration Register)
	APR_BASE	=	0xB7,	// (0x8) : BASE (Debug Base Addr.)
	APR_IDR		=	0x9F	// (0xC) : IDR (ID Register)
};



u32 g_Init_Data;
u32 g_ReadFail;

// #define SWD_SINGLE_NDMOD	5		//IO6, Direct to GND, no need control

void EngineeringTest(void);
void SpecialKeepRunFunction(unsigned char* flag);

typedef struct _st_icinfo{
	unsigned char aucId[8];
	unsigned int  uiIdLength;
	unsigned int uiPageSizeInByte;
	unsigned int uiSectorSizeByte;
	unsigned int uiBlockSizeByte;
	unsigned int uiChipSizeInPage;

	unsigned int uiInit_parameter;
	unsigned int uiEraseParameter;
	unsigned int uiProgramParameter;
	unsigned int uiReadParameter;
	unsigned int uiUnlockParameter;
	unsigned int uiLockParameter;
	unsigned int Rfu;
}IC_INFO,*PIC_INFO;

unsigned int g_databuf[10];


void SWD_LineReset(void);
u32 Write_Tranfer(u32 cmd, u32 data);
u32 Read_Tranfer(u32 cmd);
u32 Write_Reg(u32 address, u32 Data);
u32 Read_Reg(u32 address);
u32 InitSequence(void);
u32 Read_Tranfer_FIFO(u32 cmd);
void Read_To_FIFO(u32 address, u32 cnt);
void ResetSwdStatus(void);
void ProcessBar(u32 AddrIndex);

void EngineeringTest(void);
void SpecialKeepRunFunction(unsigned char* flag);
int DL_IC_Info(unsigned int Length);
void GPIO_Initialize(void);
void GPIO_Release(void);
void DisplayICInfo(void);

#endif

