#include "dbg.h"
#include "string.h"
#include "ic_function.h"
#include "MicroBlazeCore.h"
#include "Dedi_para.h"
#include "version.h"
#include "swd.h"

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

unsigned int Reverse_32bit(unsigned int value)
{
	unsigned int y, i;

	for (i=0, y=0; i<32; i++)
	{
		y <<= 1;
		if (value & (0x1<<i)) y += 0x1;
	}
    return y;
}

unsigned int Reverse_32bit1(unsigned int value)
{
	unsigned int y, i, j;

	for (i=0, j=31, y=0; i<32; i++, j--)
	{
		if (value & (0x1<<i)) y |= (0x1<<j);
	}
    return y;
}


void EngineeringTest(void)
{
	unsigned int y, y1, y2, y3, x= 0x12345A35, i;

	SWD_IO_control();

	while(1)
	{

		BusLayer_Output(32, 0);
		CLEAR_PORT(SWD_SINGLE_RST);
		Delayus(10);

		SET_PORT(SWD_SINGLE_RST);

	}


#ifndef ENG_DEBUG
//your test code start up in main
	unsigned int  y;

	reverse(0x8723fa5c);
	y = reverse1(0x8723fa5c);
//	initFlip();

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
		Wait_DFifo();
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
	TraceString("\r\nVecRst");

	WriteSram(VOFS_VER, MBZ_MAIN_VER);
	WriteSram(VOFS_BUS_VER, MBZ_BUS_VER); // please get from your bus
	WriteSram(VOFS_SUP_VER, MBZ_SUP_VER);


	GPIO_Release();
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_bus_reset)
{
	TraceString("\r\nBusRst");
	GPIO_Initialize();
	//g_EnKeepRun=1;
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_initchip)
{
	TraceString("\r\nI");
	PSW_PARA para = (const PSW_PARA)&sram[0];

	unsigned int Length = para->uiLength;

	//get ic info from Dfifo
	if(DL_IC_Info(Length))
		return FUNC_FAIL;

	TraceString("\r\nic_info backup ok, len = ");TraceHex32(Length);

	ClearFifo();

	ErrMessage("hello world");
	//g_EnKeepRun=0;
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_readid)
{
	TraceString("\r\nRId");
	unsigned int val=0;

	unsigned short ReadbackId[4]={0x55,0xAA,0x33,0x44};


	val =((val>>16) & 0xFF) |
		(val & 0xFF00) |
		((val<<16) & 0xFF0000);

	//memcpy(&ReadbackId[0], &val, sizeof(val));

	WriteSram(VOFS_ID, ReadbackId[0]);
	WriteSram(VOFS_ID+1, ReadbackId[1]);
	WriteSram(VOFS_ID+2, ReadbackId[2]);
	WriteSram(VOFS_ID+3, ReadbackId[3]);
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_read)
{
	TraceString("\r\nR");

	PSW_PARA para = (const PSW_PARA)&sram[0];
	unsigned int cmd;
	unsigned int StartAddress;
	unsigned int Length, reg_Length;
	unsigned int val;
	unsigned char part_idx;


	cmd = ReadSram(VOFS_COMMAND);

	StartAddress = para->uiStartAddress;
	Length = para->uiLength;
	reg_Length = para->uiParameter;
	part_idx = para->usPartitionIndex;
	val = mbz_ic_info.uiReadParameter;

	if(	para->uiParameter)
	{
		for(int i=0; i<reg_Length; i+=2)
		{
			Wait_UFifo();
			REG_UFIFO_DATA=0x55AA;
		}
		WriteSram(VOFS_CHECKSUM, 0);

	}
	else
	{
		for(int i=0, j=0; i<Length; i+=4, j++)
		{
			Wait_UFifo();
			if(val)
			{
				REG_UFIFO_DATA = (unsigned short)mbz_ic_info.uiReadParameter;
				REG_UFIFO_DATA = (unsigned short)part_idx;
			}
			else
			{
				REG_UFIFO_DATA = (unsigned short)j;
				REG_UFIFO_DATA = (unsigned short)part_idx;
			}
		}

	}

	ErrMessage("Read ok");
	TraceString("\r\nR Finish");
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_blankcheck)
{
	TraceString("\r\nB");

	Delayms(mbz_ic_info.uiEraseParameter);

	TraceString("\r\nB Finish");
	return FUNC_PASS;
}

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
}

static int PROCESS_DECLARE(command_erase)
{
	TraceString("\r\nE");

	Delayms(mbz_ic_info.uiEraseParameter);

	TraceString("\r\nE Finish");
	ErrMessage("erase fail");
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_program)
{
	TraceString("\r\nP");

	PSW_PARA para = (const PSW_PARA)&sram[0];
	unsigned int temp;
	unsigned int crc16;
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

	TraceString("\r\nP Finish");

	//PowerSetting(VCC_ON | VPP_HV_ON);
	VddOff();
	Delayms(500);
	VddOn();
	Delayms(500);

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

const IC_FUNC ic_func[17] =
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
	0,
	command_info
};



