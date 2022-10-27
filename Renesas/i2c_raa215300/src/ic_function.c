#include "dbg.h"
#include "string.h"
#include "ic_function.h"
#include "MicroBlazeCore.h"
#include "Dedi_para.h"
#include "version.h"
#include "sp_def.h"

#define ENG_DEBUG
#define MAX_ERR_MSG_NUM 64
#define MBZ_BUS_VER 0x100  // please get from your bus

extern const IC_INFO mbz_ic_info;
extern uDWORD opStartAddress, opLength;

char g_msg[MAX_ERR_MSG_NUM];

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
	unsigned int temp;
	unsigned short buf[IC_INFO_BUF_SIZE]={0};

	if(Length > IC_INFO_BUF_SIZE)
		return FUNC_FAIL;

	for(i=0; i<Length; i++)
	{
		do
		{
			temp = REG_FIFO_STATUS;
			temp = temp >> 16;
			temp &=0x8000;
		}while(temp);

		buf[i] = REG_DFIFO_DATA;
	}

	memcpy((void*)&mbz_ic_info, buf, sizeof(IC_INFO));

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
//	TraceString("\r\nVecRst");
	GPIO_Release();
	WriteSram(VOFS_VER, (SUPPORT_DEFAULT_CHECK<<15) | MBZ_MAIN_VER);
	WriteSram(VOFS_BUS_VER, MBZ_BUS_VER); // please get from your bus
	WriteSram(VOFS_SUP_VER, MBZ_SUP_VER);

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_bus_reset)
{
//	TraceString("\r\nBusRst");
	GPIO_Initialize();
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_initchip)
{
//	TraceString("\r\nI");
	u32 res;

	g_EnKeepRun=0;

	unsigned int Length = (ReadSram(VOFS_LENGTH_H) << 16) + ReadSram(VOFS_LENGTH_L);

	//get ic info from Dfifo
	if(DL_IC_Info(Length))
		return FUNC_FAIL;

//	TraceString("\r\nic_info backup ok, len = ");TraceHex32(Length);

	Delayms(100);		// Wait for VPP, VCC, 5V and CEN Stable
	ClearFifo();

	res = InitOp();
	if (res == g_FAIL) return FUNC_FAIL;

//	if (InitOp() == g_FAIL) return FUNC_FAIL;
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_readid)
{
//	TraceString("\r\nRId");
	u8 ReadbackId[2]={0};

	if (ReadIdOp(&ReadbackId) == g_FAIL) return FUNC_FAIL;

	WriteSram(VOFS_ID, ReadbackId[0] & 0xff);

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_read)
{
//	TraceString("\r\nR");

#ifndef Release
	if (ReadOp() == g_FAIL) return FUNC_FAIL;

#endif

//	TraceString("\r\nR Finish");
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_blankcheck)
{

//	TraceString("\r\nB Skip!!");
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_verify)
{
//	TraceString("\r\nV");

	unsigned short crc16;

	if (VerifyOp() == g_FAIL) return FUNC_FAIL;

	crc16 = REG_CRC_RESULT;
	WriteSram(VOFS_CHECKSUM, crc16); //must return crc16 to firmware level
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_erase)
{
//	TraceString("E Skip!!\r\n");
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_program)
{
//	TraceString("\r\nP");

	unsigned int temp;
	unsigned int crc16;

	if (ProgramOp() == g_FAIL) return FUNC_FAIL;

	crc16 = REG_CRC_RESULT;
	WriteSram(VOFS_CHECKSUM, crc16); //option: return crc16 to firmware level
//	TraceString("\r\nP Finish");

	// Power cycle
	VddOff();
	Delayms(500); 	// 2500);
	VddOn();
//	Delayms(100);

	return FUNC_PASS;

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

const IC_FUNC ic_func[16] =
{
	command_vec_reset,	//VCMD_RESET_VECTOR
	command_bus_reset,	//VCMD_RESET_BUS
	command_initchip,	//VCMD_INIT_CHIP
	command_readid,		//VCMD_READ_ID
	command_none,		//VCMD_UNLOCK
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
	command_info,
};



