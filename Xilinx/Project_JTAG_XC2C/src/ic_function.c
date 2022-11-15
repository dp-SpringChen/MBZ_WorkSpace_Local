#include "dbg.h"
#include "string.h"
#include "ic_function.h"
#include "MicroBlazeCore.h"
#include "Dedi_para.h"
#include "version.h"
#include "jtag_op.h"

#define ENG_DEBUG
#define MAX_ERR_MSG_NUM 64

extern const IC_INFO mbz_ic_info;

char g_msg[MAX_ERR_MSG_NUM];

#define MBZ_BUS_VER 0x100  // please get from your bus

u16 SwapByte(u16 uData)
{
	uWORD TempData, RetData;

	TempData.All = uData;
	RetData.Bytes.Byte0 = TempData.Bytes.Byte1;
	RetData.Bytes.Byte1 = TempData.Bytes.Byte0;

	return RetData.All;
}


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

	unsigned int Length = para->uiLength;

	//get ic info from Dfifo
	if(DL_IC_Info(Length))
		return FUNC_FAIL;

	TraceString("\r\nic_info backup ok, len = ");TraceHex32(Length);

	MyJTAG_IO_control();

	ClearFifo();

	DisplayICInfo();
	ErrMessage("hello world");
	//g_EnKeepRun=0;
	return FUNC_PASS;
}

u32 Read_USERCODE(void)
{
	u32 UserCode;

	JTAG_GoTLReset();
	XC2C_Command(ISC_ENABLE);

	XC2C_Command(USERCODE);
	UserCode = XC2C_ReadDR(MSB, 32, 1);

	XC2C_Command(ISC_DISABLE);

	return UserCode;
}

void Erase_Op()
{
	JTAG_GoTLReset();
	XC2C_Command(ISC_ENABLE);
	XC2C_Command(ISC_ERASE);
	Delayms(100);
	XC2C_Command(ISC_DISABLE);
}

void BlankCheck_Op()
{
	uDWORD uIDCode;
	u32 i, addr, count, EndBit;
	u32 BitLen = 274;
	u32 BitOffset;
	u32 BlockNum = 96;

	JTAG_GoTLReset();
	XC2C_Command(BYPASS);
	XC2C_Command(ISC_ENABLE);
	JTAG_ToRTI();
	Delayus(800);

	XC2C_Command(ISC_READ);

	addr = 0;
	MyJTAG_ShiftDR(MSB, 1, 7, addr);
	JTAG_ToRTI();

	for (addr=1; addr<(BlockNum+1); )
	{
		Delayus(20);
		count = (BitLen+15)/16;
		BitOffset = 16;
		for (i=0, EndBit=0; i<count; i++)
		{
			if (i==(count-1))
			{
				BitOffset = BitLen%16;
			//	EndBit = LASTBIT;
			}
			MyJTAG_ShiftDR(MSB, EndBit, BitOffset, 0xffff);
			uIDCode.All = REG_BUSLAYER_BSR1;
		}
		MyJTAG_ShiftDR(MSB, 1, 7, addr++);
		JTAG_ToRTI();
	}
	XC2C_Command(ISC_DISCHARGE);
	Delayus(20);
	XC2C_Command(ISC_INIT);
	JTAG_ToRTI();
	Delayus(800);
	XC2C_Command(ISC_DISABLE);
	XC2C_Command(BYPASS);
	Delayus(800);
	JTAG_GoTLReset();
}

void Read_Op()
{
	uDWORD uIDCode;
	u32 i, addr, count, EndBit;
	u32 BitLen = 274;
	u32 BitOffset;

	JTAG_GoTLReset();
	XC2C_Command(BYPASS);
	XC2C_Command(ISC_ENABLE);
	Delayus(800);

	for (addr=0; addr<96; addr++)
	{
		XC2C_Command(ISC_READ);
		MyJTAG_ShiftDR(MSB, 0, 7, addr);
		Delayus(20);
		count = (BitLen+31)/32;
		BitOffset = 32;
		for (i=0, EndBit=0; i<count; i++)
		{
			if (i==(count-1))
			{
				BitOffset = BitLen%32;
				EndBit = LASTBIT;
			}
			MyJTAG_ShiftDR(MSB, EndBit, BitOffset, 0);
			uIDCode.All = REG_BUSLAYER_BSR1;
		}
	}
	XC2C_Command(ISC_DISCHARGE);
	XC2C_Command(ISC_INIT);
	Delayus(20);
	XC2C_Command(ISC_INIT);
	Delayus(800);
	XC2C_Command(ISC_DISABLE);
	XC2C_Command(BYPASS);
	Delayus(800);

}

void ProgramOTF_Op()
{
	uDWORD uIDCode;
	u32 i, addr, count, EndBit;
	u32 BlockSize = 274;
	u32 BitOffset;
	u32 BlockNum = 96;

	JTAG_GoTLReset();
	XC2C_Command(ISC_ENABLE_OTF);
	Delayus(800);
	XC2C_Command(ISC_PROGRAM);

	for (addr=0; addr<BlockNum+1; addr)
	{
		count = (BlockSize+15)/16;
		BitOffset = 16;
		for (i=0, EndBit=0; i<count; i++)
		{
			if (i==(count-1))
			{
				BitOffset = BlockSize%16;
			//	EndBit = LASTBIT;
			}
			Wait_DFifo();
			MyJTAG_ShiftDR(MSB, EndBit, BitOffset, SwapByte(REG_DFIFO_DATA));
		}
		MyJTAG_ShiftDR(MSB, LASTBIT, 7, addr++);
		JTAG_ToRTI();
		Delayms(10);
	}

	XC2C_Command(ISC_DISCHARGE);
	Delayus(20);
	XC2C_Command(ISC_INIT);
	Delayus(800);
	XC2C_Command(ISC_DISABLE);
	XC2C_Command(BYPASS);
	Delayus(800);

}

static int PROCESS_DECLARE(command_readid)
{
	TraceString("\r\nRId");
	unsigned int val=0;

	uDWORD uIDCode;

	JTAG_GoTLReset();
	XC2C_Command(IDCODE);
	uIDCode.All = XC2C_ReadDR(MSB, 32, 1);

	WriteSram(VOFS_ID, SwapByte(uIDCode.Words.Word1));
	WriteSram(VOFS_ID+1, SwapByte(uIDCode.Words.Word0));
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

	BlankCheck_Op();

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

	TraceString("\r\nCRC=");TraceHex32(crc16);
	TraceString("\r\nV Finish");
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


	if(para->uiParameter)
	{
		for(int i=0; i<reg_Length; i+=2)
		{
			Wait_DFifo();
			temp = REG_DFIFO_DATA;
			WriteSram(VOFS_CHECKSUM, reg_Length);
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

	TraceString("\r\nCRC=");TraceHex32(crc16);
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

