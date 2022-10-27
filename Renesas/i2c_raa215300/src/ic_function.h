#ifndef _IC_FUNCTION_H
#define _IC_FUNCTION_H

#include "sp_def.h"
typedef int (*PFUNC_PROCESS)(unsigned short sram[16]);
#define PROCESS_DECLARE(name)	name(unsigned short sram[16])

typedef struct __st_ic_func{
	PFUNC_PROCESS operaion;
}IC_FUNC;

void EngineeringTest(void);

unsigned char g_EnKeepRun;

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
} IC_INFO, *PIC_INFO;

int DL_IC_Info(unsigned int Length);
void GPIO_Initialize(void);
void GPIO_Release(void);

void VprogEnable (void);
void VprogDisable(void);
void WriteReg(u32 SlaveAddr, u32 RegAddr, u32 Data32);
u32 ReadReg(u32 SlaveAddr, u32 RegAddr, u32 count);
u32 Get_IIC_SlaveAddr(void);
u32 InitOp(void);
u32 ReadIdOp(u8 *pData8);
u32 ReadOp(void);
u32 ProgramOp(void);
u32 VerifyOp(void);
u32 BlankOp(void);
u32 EraseOp(void);
void get_opStartAddress(void);
void get_opLength(void);

#endif
