#ifndef _IC_FUNCTION_H
#define _IC_FUNCTION_H

typedef int (*PFUNC_PROCESS)(unsigned short sram[16]);
#define PROCESS_DECLARE(name)	name(unsigned short sram[16])

typedef struct __st_ic_func{
	PFUNC_PROCESS operaion;
}IC_FUNC;

static unsigned char g_EnKeepRun = 0;

void ErrMessage(char *c);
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




#endif
