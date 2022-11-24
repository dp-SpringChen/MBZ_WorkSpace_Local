#include "dbg.h"
#include "string.h"
#include "ic_function.h"
#include "MicroBlazeCore.h"
#include "Dedi_para.h"
#include "version.h"
#include "am32.h"
#include "103HFxyM.h"

#define ENG_DEBUG
#define MAX_ERR_MSG_NUM 64

extern const IC_INFO mbz_ic_info;

char g_msg[MAX_ERR_MSG_NUM];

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
	if(g_EnKeepRun)
	{
		ReadIR_Data (IDCODE);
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
	TraceString("\r\nVecRst");

	WriteSram(VOFS_VER, MBZ_MAIN_VER);
	WriteSram(VOFS_BUS_VER, MBZ_BUS_VER); // please get from your bus
	WriteSram(VOFS_SUP_VER, MBZ_SUP_VER);

	GPIO_Release();

	g_EnKeepRun=0;
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_bus_reset)
{
	TraceString("\r\nBusRst");
	GPIO_Initialize();

	g_EnKeepRun=0;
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

	Get_OpPara();
	//get ic info from Dfifo
	if(DL_IC_Info(g_uiLength))
		return FUNC_FAIL;

	TraceString("\r\nic_info backup ok, len = ");TraceHex32(Length);

	ClearFifo();

	GPIO_Initialize();

	AM32_GPIO_Initialize();		// Buslayer

	// Has to Initial SDATA & SCLK level to Hi before enter Mode Transition Mode
	DummyBits(0);

	ModeTrasition_INIT();

	AM32_GPIO_Initialize();

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_readid)
{
	TraceString("\r\nRId");
	u32 mID;

//	AM32_GPIO_Initialize();

	mID = ((ReadIR_Data (IDCODE) >> 1) & 0x7ff);
	WriteSram(VOFS_ID, mID);

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_unlock)
{
	u32 res;

//	GPIO_Initialize();
//	AM32_GPIO_Initialize();

	res = unlock_op();

	if (res == FUNC_FAIL)
	{
		g_EnKeepRun=0;
		return FUNC_FAIL;
	}
	else
	{
		g_EnKeepRun=1;
	}
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_read)
{
//	AM32_GPIO_Initialize();

	return ReadOp();
}

static int PROCESS_DECLARE(command_blankcheck)
{
	u32 res;
//	AM32_GPIO_Initialize();
	res = ReadOp();

	Delayus(150);
	DummyBits(6);
	return res;
}

static int PROCESS_DECLARE(command_verify)
{
	u32 res, crc16;

//	AM32_GPIO_Initialize();

	res = ReadOp();

	crc16 = REG_CRC_RESULT;
	if(g_uiParameter) crc16 = 0;

	WriteSram(VOFS_CHECKSUM, crc16); // return crc16 to firmware level

	return res;
}

static int PROCESS_DECLARE(command_erase)
{
//	AM32_GPIO_Initialize();

	if (g_SecurityState == LOCK) return FUNC_FAIL;
	return EraseOp();
}

static int PROCESS_DECLARE(command_program)
{
	TraceString("\r\nP");

	PSW_PARA para = (const PSW_PARA)&sram[0];
	u32 res, crc16;

	AM32_GPIO_Initialize();



	Get_OpPara();

	if (g_SecurityState == LOCK)
	{
		ReleaseDfifo(g_uiLength);
		res = FUNC_FAIL;
	}
	else res = ProgramOp();

	crc16 = REG_CRC_RESULT;
	if(g_uiParameter) crc16 = 0;

	WriteSram(VOFS_CHECKSUM, crc16); //option: return crc16 to firmware level

	return res;
}


static int PROCESS_DECLARE(command_info)
{
	PSW_PARA para = (const PSW_PARA)&sram[0];

	if(para->usPartitionIndex == 0)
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

	}
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_none)
{
	return FUNC_PASS;
}

const IC_FUNC ic_func[17] =
{
	command_vec_reset,	//VCMD_RESET_VECTOR
	command_bus_reset,	//VCMD_RESET_BUS
	command_initchip,	//VCMD_INIT_CHIP
	command_readid,		//VCMD_READ_ID
	command_unlock,		//VCMD_UNLOCK
	command_erase,		//VCMD_ERASE
	command_blankcheck,	//VCMD_BLANK_CHECK
	command_program,	//VCMD_PROGRAM
	command_verify,		//VCMD_VERIFY
	command_read,		//VCMD_READ
	0,
	0,
	0,
	0,
	0,
	command_none,
	command_info
};

// end of file




