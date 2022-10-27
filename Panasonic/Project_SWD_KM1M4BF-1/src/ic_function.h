#ifndef _IC_FUNCTION_H
#define _IC_FUNCTION_H

#include "sp_def.h"

typedef int (*PFUNC_PROCESS)(unsigned short sram[16]);
#define PROCESS_DECLARE(name)	name(unsigned short sram[16])

typedef struct __st_ic_func{
	PFUNC_PROCESS operaion;
}IC_FUNC;

static unsigned char g_EnKeepRun = 0;

#define SWDID (0x2BA01477)			// KM1M4BF is ARM-M4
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

u32 Write_Tranfer(u32 cmd, u32 data);
u32 Read_Tranfer(u32 cmd);
u32 Write_Reg(u32 address, u32 Data);
u32 Read_Reg(u32 address);
u32 InitSequence(void);
u32 Read_Tranfer_FIFO(u32 cmd);
void Read_To_FIFO(u32 address, u32 cnt);
void ResetSwdStatus(void);
void ProcessBar(u32 AddrIndex);

#endif
