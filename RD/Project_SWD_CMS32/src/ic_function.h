#ifndef _IC_FUNCTION_H
#define _IC_FUNCTION_H

typedef int (*PFUNC_PROCESS)(unsigned short sram[16]);
#define PROCESS_DECLARE(name)	name(unsigned short sram[16])

typedef struct __st_ic_func{
	PFUNC_PROCESS operaion;
}IC_FUNC;

unsigned char g_EnKeepRun;

#define SWDID	0x0BC11477

unsigned int InitSequence(void);
unsigned int ResetSwdStatus(void);
unsigned int Write_Tranfer(unsigned int cmd, unsigned int data);
unsigned int Read_Tranfer(unsigned int cmd);
unsigned int Read_Tranfer_FIFO(unsigned int cmd);
unsigned int Write_Reg(unsigned int address, unsigned int Data);
unsigned int Read_Reg(unsigned int address);
void Read_To_FIFO(unsigned int address, unsigned int cnt);
unsigned int FIFOto32bits(void);
unsigned int CheckStatus(unsigned int cnt);

#define FLSTS	 		0x40020000
#define FLOPMD1			0x40020004
#define FLOPMD2			0x40020008
#define FLERMD			0x4002000C
#define FLPROT			0x40020020

/* Cortex-M debug registers (ARMv6-M / ARMv7-M) */
#define DHCSR			0xE000EDF0		// Debug Halting Control and Status
#define DEMCR			0xE000EDFC		// Debug Exception and Monitor Control
#define AIRCR			0xE000ED0C		// Application Interrupt and Reset Control
#define DFSR			0xE000ED30		// Debug Fault Status (bit3 VCATCH, bit1 BKPT, bit0 HALTED)

#define DHCSR_DBGKEY		0xA05F0000
#define DHCSR_C_DEBUGEN		(1u << 0)
#define DHCSR_C_HALT		(1u << 1)
#define DHCSR_S_HALT		(1u << 17)
#define DHCSR_S_RESET_ST	(1u << 25)
#define DEMCR_VC_CORERESET	(1u << 0)
#define AIRCR_SYSRESETREQ	(0x05FA0000 | (1u << 2))

#define DP_CSYSPWRUPACK		(1u << 31)
#define DP_CDBGPWRUPACK		(1u << 29)

unsigned int SWD_HaltCPU(void);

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
