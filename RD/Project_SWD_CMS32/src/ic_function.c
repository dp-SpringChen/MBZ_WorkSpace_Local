#include "dbg.h"
#include "string.h"
#include "ic_function.h"
#include "MicroBlazeCore.h"
#include "Dedi_para.h"
#include "version.h"
#include "SWD.h"

/*
 * SWD_TRACE
 *   0 : production. All TraceString()/TraceHex32() in this file are compiled
 *       out, including their arguments (diagnostic SWD reads such as
 *       Read_Reg(DFSR), Read_Tranfer(0x8D)), and the diagnostic-only SWD
 *       accesses (HALT_DIAG, CheckResetEvent, DFSR) are removed -> faster.
 *   1 : debug. UART trace + diagnostics as before.
 */
#define SWD_TRACE	0

#if (SWD_TRACE == 0)
#define TraceString(s)	do { } while (0)
#define TraceHex32(v)	do { } while (0)
#endif

#define ENG_DEBUG
#define MAX_ERR_MSG_NUM 64

extern IC_INFO mbz_ic_info;		// defined in Your_Bus.c (not const: written by DL_IC_Info)

char g_msg[MAX_ERR_MSG_NUM];

// diagnostic: SWD transfers that gave up after 10 retries, and their last ACK
// ACK: 1 = OK, 2 = WAIT, 4 = FAULT, 7 = no response
unsigned int g_swd_fail = 0, g_swd_last_ack = 0;

const int option_byte[12]={	0xFF53FFAC, 0xFF00FFFF, 0xFFFFFFFF, 0xFFFFFFFF,
							0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
							0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF
};

#define MBZ_BUS_VER 0x100  // please get from your bus

void ErrMessage(char *c)
{
	int i=0;

	memset(g_msg,0,MAX_ERR_MSG_NUM);

	for(i=0; i<MAX_ERR_MSG_NUM; i++)
	{
		if(c[i]==0)
			break;
	}
	memcpy(g_msg, c, i);
}

void EngineeringTest(void)
{
#ifdef ENG_DEBUG
//your test code start up in main


#endif
}

void SpecialKeepRunFunction(unsigned char* flag)
{
	if(*flag)
	{
		TraceString("\r\nKeepRun");
		Delayms(1);
	}
}

int DL_IC_Info(unsigned int Length)
{
    int i;
    unsigned short *buf = (unsigned short*)&mbz_ic_info;

    if(Length > sizeof(IC_INFO))
        return FUNC_FAIL;

    for(i=0; i<Length; i++)
    {
        Wait_DFifo();
        buf[i] = REG_DFIFO_DATA;
    }

    return FUNC_PASS;
}

void GPIO_Initialize(void)
{
	REG_GPIO_IN_OUT_CONFIG = 0;
	REG_GPIO_FORCE = 0 ;
}

void GPIO_Release(void)
{
	REG_GPIO_FUNCTION_CONFIG = 0; //set to GPIO feature
	REG_GPIO_IN_OUT_CONFIG = 0; // all input
}

static int PROCESS_DECLARE(command_vec_reset)
{
    //TraceString("\r\nVecRst");

    WriteSram(VOFS_BUS_VER, MBZ_BUS_VER);   // please get from your bus

    GPIO_Release();
    return FUNC_PASS;
}

static int PROCESS_DECLARE(command_bus_reset)
{
    //TraceString("\r\nBusRst");
    GPIO_Initialize();
    //g_EnKeepRun=1;
    return FUNC_PASS;
}

void DisplayICInfo()
{
    TraceHex32(mbz_ic_info.uiPageSizeInByte);
    TraceHex32(mbz_ic_info.uiInit_parameter);
    TraceHex32(mbz_ic_info.uiProgramParameter);
    TraceHex32(mbz_ic_info.uiReadParameter);
}

static int PROCESS_DECLARE(command_initchip)
{
	TraceString("\r\nI");
	PSW_PARA para = (const PSW_PARA)&sram[0];
	unsigned int res;

	unsigned int Length = para->uiLength;

	//get ic info from Dfifo
	if(DL_IC_Info(Length))
		return FUNC_FAIL;

	// Reset DFIFO + CRC module after the IC info download, so the first
	// Program/Verify of a session starts from a clean CRC (same state as after
	// a previous Program/Verify, which end with ClearDFifoBreakdown()).
	// FifoControl() for Program/Verify (0xC422/0x4422) does NOT reset CRC,
	// so without this the 1st loop after boot got a wrong VOFS_CHECKSUM.
	ClearDFifoBreakdown();

	//TraceString("\r\nic_info backup ok, len = ");TraceHex32(Length);
//	ClearFifo();
	SWD_IO_control();
	CLEAR_PORT(SWD_SINGLE_RST);

	VddOn();
	Delayms(50);

	if(InitSequence() == 1)
		return FUNC_FAIL;

//	if (ResetSwdStatus()) return FUNC_FAIL;

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_readid)
{
	TraceString("\r\nRId");

	unsigned short ReadbackId[4]={0x55,0xAA,0x33,0x44};
	unsigned int Device_ID;

	unsigned int len;

	Device_ID = Read_Tranfer(0xA5);
	// limit copy length: Device_ID is only 4 bytes (ReadbackId 8 bytes)
	len = mbz_ic_info.uiIdLength;
	if (len > sizeof(Device_ID))
		len = sizeof(Device_ID);
	memcpy(&ReadbackId[0], &Device_ID, len);


	WriteSram(VOFS_ID, ReadbackId[0]);
	WriteSram(VOFS_ID+1, ReadbackId[1]);
	WriteSram(VOFS_ID+2, ReadbackId[2]);
	WriteSram(VOFS_ID+3, ReadbackId[3]);
	return FUNC_PASS;
}

/* diagnostic only: was the chip reset / is CPU still halted since initchip?
 * DHCSR bit25 S_RESET_ST = 1 : a reset happened (WDT/LVD/...) since last read
 * DHCSR bit17 S_HALT     = 0 : CPU is running (customer code may write flash) */
#if SWD_TRACE
static void CheckResetEvent(char *tag)
{
	unsigned int v = Read_Reg(DHCSR);
	TraceString(tag);TraceHex32(v);
	if (v & DHCSR_S_RESET_ST)	TraceString(" RESET!");
	if (!(v & DHCSR_S_HALT))	TraceString(" RUNNING!");
}
#endif

static int PROCESS_DECLARE(command_read)
{
	unsigned int res = 0, address = 0;

	//TraceString("Read\r\n");
	PSW_PARA para = (const PSW_PARA)&sram[0];
	unsigned short crc16;
	unsigned int cmd, StartAddress;
	unsigned int Length, reg_Length;
	unsigned char part_idx;

	StartAddress = para->uiStartAddress;
	Length = para->uiLength;
	reg_Length = para->uiParameter;
	part_idx = para->usPartitionIndex;
	cmd = ReadSram(VOFS_COMMAND);

//	TraceHex32(StartAddress);
//	TraceHex32(Length);

	//v104 add	for G2U
	if(cmd == VCMD_VERIFY)
	{
		Wait_DFifo();
		Delayms(10);
#if SWD_TRACE
		CheckResetEvent("\r\nV DHCSR = ");	// diagnostic only
#endif
	}

//	if(	para->uiParameter)
	if(part_idx == 2)
	{
		return FUNC_PASS;
	}
	else
	{
		//clear the FLSTS and FLERMD
		Write_Reg(FLSTS, 0x01);

		for(int i=0; i<Length ;i+=512)
		{
			if(ReadSram(VOFS_COMMAND) == VCMD_READ)
			{
				Read_To_FIFO(StartAddress, 512);
			}
			else if(ReadSram(VOFS_COMMAND) == VCMD_BLANK_CHECK)
			{
				address = StartAddress;
				for(int j=0; j<512; j+=4)
				{
					Write_Tranfer(0x8B, address + j);
					//Read_Tranfer(0xA5);
					Read_Tranfer(0x9F);
					if(Read_Tranfer(0xBD) != 0xFFFFFFFF)
						return FUNC_FAIL;
				}
			}
			else if(ReadSram(VOFS_COMMAND) == VCMD_VERIFY)
			{
				Read_To_FIFO(StartAddress, 512);
				res = REG_CMP_RESULT;
			}

			WriteSram(VOFS_LAST_SUCCESS_L, StartAddress&0xFFFF);
			WriteSram(VOFS_LAST_SUCCESS_H, StartAddress>>16);
			if(res != 0)
			{
				ReleaseDfifo(Length-(i + 512));
				return FUNC_FAIL;
			}
			StartAddress += 512;

//			Delayms(1);

	//		WriteSram(VOFS_LAST_SUCCESS_L, StartAddress&0xFFFF);
	//		WriteSram(VOFS_LAST_SUCCESS_H, StartAddress>>16);
		}
	}

   if((reg_Length == 0) && (cmd == VCMD_VERIFY))
	{
		WriteSram(VOFS_CHECKSUM, REG_CRC_RESULT);
		//Delayms(10);
		ClearDFifoBreakdown();				//remove v106
	}

	TraceHex32(res);
	//TraceString("Read Finish\r\n");
	return FUNC_PASS;
}
/*
static int PROCESS_DECLARE(command_blankcheck)
{
	TraceString("\r\nB");

	Delayms(mbz_ic_info.uiEraseParameter);

	TraceString("\r\nB Finish");
	return FUNC_PASS;
}*/
/*
static int PROCESS_DECLARE(command_verify)
{
	TraceString("\r\nV");

	PSW_PARA para = (const PSW_PARA)&sram[0];
	unsigned short temp;
	unsigned short crc16;
	unsigned int StartAddress;
	unsigned int Length, reg_Length;
	unsigned char part_idx;

	StartAddress = para->uiStartAddress;
	Length = para->uiLength;
	reg_Length = para->uiParameter;
	part_idx = para->usPartitionIndex;

	if(	para->uiParameter)
	{
		for(int i=0; i<reg_Length; i+=2)
		{
			Wait_DFifo();
			temp = REG_DFIFO_DATA;
		}
		WriteSram(VOFS_CHECKSUM, 0);

	}
	else
	{
		for(int i=0; i<Length; i+=2)
		{
			Wait_DFifo();
			temp = REG_DFIFO_DATA;
		}
		crc16 = REG_CRC_RESULT;
		WriteSram(VOFS_CHECKSUM, crc16); //option: return crc16 to firmware level

	}

	return FUNC_PASS;
}*/

static int PROCESS_DECLARE(command_erase)
{
	PSW_PARA para = (const PSW_PARA)&sram[0];
	unsigned int StartAddress;
	unsigned int Length;

	TraceString("\r\nE");

	for(int j=0; j<2; j++)
	{
		if(InitSequence() == 1)
			return FUNC_FAIL;

//		if (ResetSwdStatus()) return FUNC_FAIL;

		StartAddress = para->uiStartAddress;
		Length = para->uiLength;

		Write_Reg(FLSTS, 0x01);

		for(int i=0; i<Length; i+=512)
		{
			//Delayms(mbz_ic_info.uiEraseParameter);
			//ChipErase
			//step1 set ERMD0=1 and ERMD1=0
			Write_Reg(FLERMD, 0x10);
			//step2 unlock
			Write_Reg(FLPROT, 0xF1);
			Delayms(1);
			//step3 set FLOPMD1=0x55
			Write_Reg(FLOPMD1, 0x55);
			//step3 set FLOPMD2=0xAA
			Write_Reg(FLOPMD2, 0xAA);
			//step4 write any value to memory
			Write_Reg(StartAddress, 0xFFFFFFFF);
			Delayms(1);

			if(CheckStatus(10000) == 1)
				return FUNC_FAIL;

			//clear the FLSTS and FLERMD
			Write_Reg(FLSTS, 0x01);
			Write_Reg(FLERMD, 0x00);
			Write_Reg(FLPROT, 0x00);
			StartAddress+=512;
		}
	}
	//TraceString("\r\nE Finish");
	//ErrMessage("erase fail");
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_program)
{
	TraceString("\r\nP");

	PSW_PARA para = (const PSW_PARA)&sram[0];
	unsigned int crc16;
	unsigned int cmd, StartAddress;
	unsigned int Length, reg_Length;
	unsigned char part_idx;
	unsigned int P_data;

	StartAddress = para->uiStartAddress;
	Length = para->uiLength;
	reg_Length = para->uiParameter;
	part_idx = para->usPartitionIndex;
	cmd = ReadSram(VOFS_COMMAND);

    //add the delay time after the first DFIFO(fix the issue for G2U)
    Wait_DFifo();
    Delayms(10);

	if(para->uiParameter)
	{

	}
	else
	{
		//clear the FLSTS
		Write_Reg(FLSTS, 0x01);
		Delayms(1);
		//step1 unlock
		Write_Reg(FLPROT, 0xF1);
		Delayms(1);
		Wait_DFifo();
		g_swd_fail = 0;
		for(int i=0; i<Length; i+=4)
		{
			//step2 set FLOPMD1=0xAA
			Write_Reg(FLOPMD1, 0xAA);
			//step2 set FLOPMD0=0x55
			Write_Reg(FLOPMD2, 0x55);
			Write_Reg(StartAddress, FIFOto32bits());
//			Delayus(50);

			StartAddress += 4;

			WriteSram(VOFS_LAST_SUCCESS_L, StartAddress&0xFFFF);
			WriteSram(VOFS_LAST_SUCCESS_H, StartAddress>>16);

			if(CheckStatus(100) == 1)
			{
				// diagnostic only (failure path)
				TraceString("\r\nP fail i = ");TraceHex32(i);
				TraceString(" addr = ");TraceHex32(StartAddress - 4);
				TraceString(" swdfail = ");TraceHex32(g_swd_fail);
				TraceString(" ack = ");TraceHex32(g_swd_last_ack);
				TraceString("\r\n  STAT = ");TraceHex32(Read_Tranfer(0x8D));
#if SWD_TRACE
				Write_Tranfer(0x81, 0x0000001F);	// DAPABORT + clear sticky
#endif
				TraceString(" FLSTS = ");TraceHex32(Read_Reg(FLSTS));
				TraceString(" FLPROT = ");TraceHex32(Read_Reg(FLPROT));
				TraceString(" DHCSR = ");TraceHex32(Read_Reg(DHCSR));
				ReleaseDfifo(Length-(i + 4));
				return FUNC_FAIL;
			}

			//clear the FLSTS
			Write_Reg(FLSTS, 0x01);
		}
	}

    crc16 = 0xFFFFFFFF;
    if(reg_Length == 0)
    {
        crc16 = REG_CRC_RESULT;
        WriteSram(VOFS_CHECKSUM, crc16);
        //Delayms(10);
        ClearDFifoBreakdown();				//remove v106
    }

	TraceString("\r\nP Finish");
	// diagnostic only: compare 1st / 2nd loop (host checks VOFS_CHECKSUM)
	TraceString(" start = ");TraceHex32(para->uiStartAddress);
	TraceString(" len = ");TraceHex32(Length);
	TraceString(" end = ");TraceHex32(StartAddress);
	TraceString(" crc = ");TraceHex32(crc16);
	TraceString(" swdfail = ");TraceHex32(g_swd_fail);

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_info)
{
	PSW_PARA para = (const PSW_PARA)&sram[0];

	/*if(para->usPartitionIndex == 0)
	{
		WriteSram(VOFS_VER, MBZ_MAIN_VER);
		WriteSram(VOFS_BUS_VER, MBZ_BUS_VER); // please get from your bus
		WriteSram(VOFS_SUP_VER, MBZ_SUP_VER);
	}
	else if(para->usPartitionIndex == 1)
	{

		for(int i=0;i<MAX_ERR_MSG_NUM;i+=2)
		{
			REG_UFIFO_DATA = (g_msg[i+1]<<8) | g_msg[i];
		}
	}*/

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_none)
{
	return FUNC_PASS;
}

unsigned int InitSequence(void)
{
	unsigned int Init_Data, i, ret;

	for(i = 0; i < 20; i++)
	{
		Delayms(50);
		CLEAR_PORT(SWD_SINGLE_RST);
		Delayms(50);

		BusLayer_Output(0,0);
		Delayus(200);

		BusLayer_Output(0,1);
		Delayus(200);

		SWD_IO_control();
		JTAGToSWD();

		Init_Data = Read_Tranfer(0xA5);
		if(Init_Data == SWDID)
		{
			if (ResetSwdStatus() == FUNC_PASS) return FUNC_PASS;	// CPU halted
		}

		Delayms(10);
		SET_PORT(SWD_SINGLE_RST);
	}
	return FUNC_FAIL;
}

unsigned int InitSequence1(void)
{
	unsigned int Init_Data, i, ret;

	for(i = 0; i < 20; i++)
	{
		SWD_IO_control();
		Delayms(10);

		SET_PORT(SWD_SINGLE_RST);

		Delayms(10);						//reset TEST logic

		CLEAR_PORT(SWD_SINGLE_RST);
		Delayus(200);
		SET_PORT(SWD_SINGLE_RST);
		Delayus(200);

		BusLayer_Output(0,0);
		Delayus(200);

		BusLayer_Output(0,1);
		Delayus(200);

		SWD_IO_control();
		JTAGToSWD();

		Init_Data = Read_Tranfer(0xA5);
		if(Init_Data == SWDID)
			return FUNC_PASS;
	}
	return FUNC_FAIL;
}

unsigned int ResetSwdStatus(void)
{
	unsigned int pw_to, stat = 0;

	//DP-STAT(R)		0x8D => 0xF4000000
//	Read_Tranfer(0x8D);

	//Write DP-CTRL = 0xFC000000
//	Write_Tranfer(0xA9, 0xFC000041);

	//DP-STAT(R)		0x8D => 0xF4000000
//	Read_Tranfer(0x8D);

	//DP-ABORT(W)	0x81 => 0x0000001F
	//  bit0 DAPABORT: cancel a stuck AP transaction (AP WAIT forever)
	//  bit1..4      : clear STKCMP/STKERR/WDERR/ORUNERR sticky flags
	Write_Tranfer(0x81, 0x0000001F);

	//Write DP-CTRL: CSYSPWRUPREQ | CDBGPWRUPREQ
	Write_Tranfer(0xA9, 0x50000000);

	//DP-STAT(R) 0x8D: wait CSYSPWRUPACK & CDBGPWRUPACK
	for (pw_to = 0; pw_to < 100; pw_to++)
	{
		stat = Read_Tranfer(0x8D);
		if ((stat & (DP_CSYSPWRUPACK | DP_CDBGPWRUPACK)) == (DP_CSYSPWRUPACK | DP_CDBGPWRUPACK))
			break;
		Delayus(100);
	}
	TraceString("\r\nDP-STAT = ");TraceHex32(stat);

	//DP-SEL(W)		0xB1 <= 0x------F-
//	Write_Tranfer(0xB1, 0xF0);

	//AP-ID(R)		0x9F => 0x14770011
//	Read_Tranfer(0x9F);

	//AP-ROM(R)		0xB7 => 0xE00FF003(STM32)
//	Read_Tranfer(0xB7);

	//AP-CFG(R)		0xAF => ?
//	Read_Tranfer(0xAF);

	//DP-BUF(R)		0xBD => Last AP Cmd Value.
//	Read_Tranfer(0xBD);

	//DP-SEL(W)		0xB1 <= 0x------0-
	Write_Tranfer(0xB1, 0x00);

	//AP-CSW(W)	0xA3 => auto Plus, DWORD
	Write_Tranfer(0xA3, 0x23000012);
	Delayus(10);
	//Read DP-ID = 0x1BA01477
	Read_Tranfer(0xA5);

	return SWD_HaltCPU();
}

/* Re-arm DAP after a system reset: clear sticky errors, restore SELECT/CSW */
static void ResetSwdStatusLite(void)
{
	Write_Tranfer(0x81, 0x0000001F);	// DP-ABORT: DAPABORT + clear sticky flags
	Write_Tranfer(0xB1, 0x00);			// DP-SELECT: AP0, bank0
	Write_Tranfer(0xA3, 0x23000012);	// AP-CSW: 32-bit, auto-inc
	Read_Tranfer(0xA5);
}

/* Poll DHCSR.S_HALT, return 1 if CPU halted */
static unsigned int WaitHalted(unsigned int timeout)
{
	unsigned int v1 = 0;

	while (timeout--)
	{
		v1 = Read_Reg(DHCSR);
		if (v1 & DHCSR_S_HALT)
		{
			TraceString("\r\nHalted DHCSR = ");TraceHex32(v1);
			return 1;
		}
		Delayms(2);
	}
	TraceString("\r\nNot halted DHCSR = ");TraceHex32(v1);
	return 0;
}

/*
 * Halt Cortex-M CPU through SWD (connect under reset).
 * Precondition: nRST held low, SWD connected, DP powered up, CSW set.
 * 1. DHCSR = DBGKEY | C_DEBUGEN | C_HALT   -> request halt
 * 2. DEMCR.VC_CORERESET = 1                -> catch reset vector
 * 3. release nRST                          -> core halts on 1st instruction
 * 4. fallback: AIRCR.SYSRESETREQ soft reset (VC_CORERESET still armed)
 * 5. clear VC_CORERESET, CPU stays halted
 */
/*
 * HALT_MODE_FAST
 *   1 : release nRST and immediately re-connect + halt in a tight loop,
 *       so the CPU is stopped during startup code, BEFORE main() runs the
 *       customer FE00 record init (fw 0x271C: check "TMLB" @0xFE00, if
 *       invalid -> erase 0xFE00 + write default record).
 *   0 : original v1 flow (5ms after nRST release, customer code may run).
 */
#define HALT_MODE_FAST		1
#define FAST_HALT_TRY		100
#define HALT_DIAG			SWD_TRACE	// 1: trace MEM/DP-STAT for NG device analysis

/*
 * DP-STAT (CTRL/STAT) bits for diagnosis
 *   bit5 STICKYERR : AP access got FAULT  -> access refused (e.g. protection)
 *   bit7 WDATAERR, bit4 STICKYCMP, bit1 STICKYORUN
 *   no error bit but AP keeps failing      -> AP WAIT forever (bus stalled)
 */

/* full SWD re-sync: line reset + IDCODE + clear sticky + power-up + AP0/CSW */
static unsigned int SwdReconnect(void)
{
	JTAGToSWD();
	if (Read_Tranfer(0xA5) != SWDID)
		return 0;
	Write_Tranfer(0x81, 0x0000001F);	// DP-ABORT: DAPABORT + clear sticky flags
	Write_Tranfer(0xA9, 0x50000000);	// DP-CTRL : CSYSPWRUPREQ | CDBGPWRUPREQ
	Write_Tranfer(0xB1, 0x00);			// DP-SELECT: AP0, bank0
	Write_Tranfer(0xA3, 0x23000012);	// AP-CSW: 32-bit, auto-inc
	return 1;
}

unsigned int SWD_HaltCPU(void)
{
#if SWD_TRACE
	unsigned int dfsr;
#endif
#if HALT_MODE_FAST
	unsigned int k, v1 = 0, conn = 0;
#endif

	// 1+2 : arm halt & reset vector catch (still in reset)
	Write_Reg(DHCSR, DHCSR_DBGKEY | DHCSR_C_DEBUGEN | DHCSR_C_HALT);
	Write_Reg(DEMCR, DEMCR_VC_CORERESET);
	Delayus(100);

#if HALT_DIAG
	// diagnostic: is memory readable while nRST is low?
	// MEM[0] = initial SP (good device fw: 0x20000AE8), 0x00000001 = access failed
	TraceString("\r\nRst MEM[0] = ");TraceHex32(Read_Reg(0x00000000));
	TraceString(" STAT = ");TraceHex32(Read_Tranfer(0x8D));
	Write_Tranfer(0x81, 0x0000001F);	// DAPABORT + clear sticky
#endif

#if HALT_MODE_FAST
	// 3 : release nRST, then re-connect + halt as fast as possible
	SET_PORT(SWD_SINGLE_RST);

	for (k = 0; k < FAST_HALT_TRY; k++)
	{
		if (!SwdReconnect())
			continue;					// chip still booting, SWD not ready
		conn++;
		Write_Reg(DHCSR, DHCSR_DBGKEY | DHCSR_C_DEBUGEN | DHCSR_C_HALT);
		Write_Reg(DEMCR, DEMCR_VC_CORERESET);
		v1 = Read_Reg(DHCSR);
		if ((v1 != FUNC_FAIL) && (v1 & DHCSR_S_HALT))
			break;
	}
	TraceString("\r\nFastHalt k = ");TraceHex32(k);
	TraceString(" DHCSR = ");TraceHex32(v1);
	TraceString(" conn = ");TraceHex32(conn);

	if (k == FAST_HALT_TRY)
	{
		// fast halt failed -> re-sync link and fall back to v1 flow
		TraceString("\r\nFastHalt fail, fallback");
#if HALT_DIAG
		TraceString(" STAT = ");TraceHex32(Read_Tranfer(0x8D));
#endif
		SwdReconnect();
#else
	// 3 : release nRST
	SET_PORT(SWD_SINGLE_RST);
	{
#endif
		Delayms(5);

		// re-issue in case writes were dropped while in reset
		Write_Reg(DHCSR, DHCSR_DBGKEY | DHCSR_C_DEBUGEN | DHCSR_C_HALT);
		Write_Reg(DEMCR, DEMCR_VC_CORERESET);

		if (!WaitHalted(50))
		{
			// 4 : software system reset, core halts at reset vector
			TraceString("\r\nSYSRESETREQ");
			Write_Reg(AIRCR, AIRCR_SYSRESETREQ);
			Delayms(5);
			ResetSwdStatusLite();
			if (!WaitHalted(50))
				return FUNC_FAIL;
		}
	}

	// diagnostic only (CPU already halted): why did it halt?
	// DFSR bit3 VCATCH = halted at reset vector -> no customer code executed
	// DFSR bit0 HALTED only = halted by C_HALT after running for a while
#if SWD_TRACE
	dfsr = Read_Reg(DFSR);
	TraceString("\r\nDFSR = ");TraceHex32(dfsr);
#endif

	// 5 : KEEP DEMCR.VC_CORERESET armed for the whole session:
	//     any later reset (WDT / LVD / power dip during program) will halt
	//     at reset vector instead of running customer code (FE00 write).
	//     Read DHCSR to clear S_RESET_ST sticky (used by CheckResetEvent()).
	Read_Reg(DHCSR);

	return FUNC_PASS;
}

unsigned int Write_Tranfer(unsigned int cmd, unsigned int data)
{
	unsigned int i, ACK;
	for (i = 0; i < 10; i++)
	{
		SWD_CMD(cmd);
		ACK = SWD_ACK();
		if (ACK == 0x01)	//ACK OK
			break;
		// WAIT/FAULT (or no response): SWD protocol requires a turnaround
		// cycle before the host drives the next request, otherwise the retry
		// is shifted by 1 bit and the target loses sync (protocol error).
		Trn_Bit();
	}
	if(i == 10)
	{
		g_swd_fail++;
		g_swd_last_ack = ACK;
		return FUNC_FAIL;
	}

	SWD_WData(data);

//	SWD_Dummy(8);
	return FUNC_PASS;
}

unsigned int Read_Tranfer(unsigned int cmd)
{
	unsigned int i, ACK, R_Data;
	for (i = 0; i < 10; i++)
	{
		SWD_CMD(cmd);
		ACK = SWD_ACK();
		if (ACK == 0x01)	//ACK OK
			break;
		// WAIT/FAULT (or no response): SWD protocol requires a turnaround
		// cycle before the host drives the next request, otherwise the retry
		// is shifted by 1 bit and the target loses sync (protocol error).
		Trn_Bit();
	}
	if(i == 10)
	{
		g_swd_fail++;
		g_swd_last_ack = ACK;
		return FUNC_FAIL;
	}

	R_Data =SWD_RData();
//	SWD_Dummy(8);
 	return R_Data;
}

unsigned int Read_Tranfer_FIFO(unsigned int cmd)
{
	unsigned int i, ACK, R_Data;
	for (i = 0; i < 10; i++)
	{
		SWD_CMD(cmd);
		ACK = SWD_ACK();
		if (ACK == 0x01)	//ACK OK
			break;
		// WAIT/FAULT (or no response): SWD protocol requires a turnaround
		// cycle before the host drives the next request, otherwise the retry
		// is shifted by 1 bit and the target loses sync (protocol error).
		Trn_Bit();
	}
	if(i == 10)
	{
		g_swd_fail++;
		g_swd_last_ack = ACK;
		return FUNC_FAIL;
	}

	R_Data =SWD_RData_FIFO();
	return R_Data;
}

unsigned int Write_Reg(unsigned int address, unsigned int Data)
{
	Write_Tranfer(0x8B, address);
	Write_Tranfer(0xBB, Data);
}

unsigned int Read_Reg(unsigned int address)
{
	Write_Tranfer(0x8B, address);
	Read_Tranfer(0xA5);
	Read_Tranfer(0x9F);
	return Read_Tranfer(0xBD);
}

void Read_To_FIFO(unsigned int address, unsigned int cnt)
{
	Write_Tranfer(0x8B, address);
	Read_Tranfer(0xA5);
	Read_Tranfer(0x9F);
	for (int i = 1; i < (cnt/4); i++)
	{
		Read_Tranfer_FIFO(0x9F);
	}
	Read_Tranfer_FIFO(0xBD);
}

unsigned int CheckStatus(unsigned int cnt)
{
	unsigned int i;

	for (i = 0; i < cnt; i++)
	{
		Write_Tranfer(0x8B, FLSTS);
		Read_Tranfer(0xA5);
		Read_Tranfer(0x9F);
		//OVF[0] = 1
		if ((Read_Tranfer(0xBD) & 0xFF) == 0x01)
			break;
	}
	if (i == cnt)
		return 1;

	return 0;
}

unsigned int FIFOto32bits(void)
{
	unsigned int Data_0, Data_1;

	Wait_DFifo();
	Data_0 = REG_DFIFO_DATA;
	Data_0 = Data_0 & 0xFFFF;
	Wait_DFifo();
	Data_1 = REG_DFIFO_DATA;
	Data_1 = (Data_1 << 16) & 0xFFFF0000;
	Data_1 |= Data_0;
	return (Data_1);
}


const IC_FUNC ic_func[17] =
{
	command_vec_reset,	//VCMD_RESET_VECTOR
	command_bus_reset,	//VCMD_RESET_BUS
	command_initchip,	//VCMD_INIT_CHIP
	command_readid,		//VCMD_READ_ID
	command_none,		//VCMD_UNLOCK
	command_erase,		//VCMD_ERASE
	command_read,		//VCMD_BLANK_CHECK
	command_program,	//VCMD_PROGRAM
	command_read,		//VCMD_VERIFY
	command_read,		//VCMD_READ
	0,
	0,
	0,
	0,
	0,
	0,
	command_info
};



