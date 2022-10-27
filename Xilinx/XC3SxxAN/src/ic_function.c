#include "dbg.h"
#include "string.h"
#include "ic_function.h"
#include "MicroBlazeCore.h"
#include "Dedi_para.h"
#include "version.h"
#include "sp_def.h"
#include "Jtag_op.h"

#define ENG_DEBUG
#define MAX_ERR_MSG_NUM 1 // 64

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
//	u32 ret, Data32;

#ifdef ENG_DEBUG
//your test code start up in main

#endif
}

void SpecialKeepRunFunction(unsigned char* flag)
{
	if(*flag)
	{

//		TraceString("\r\nKeepRun");
	//	Delayms(1);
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
	WriteSram(VOFS_VER, MBZ_MAIN_VER);
	WriteSram(VOFS_BUS_VER, MBZ_BUS_VER); // please get from your bus
	WriteSram(VOFS_SUP_VER, MBZ_SUP_VER);

	GPIO_Release();
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_bus_reset)
{
	GPIO_Initialize();
	//g_EnKeepRun=1;
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_initchip)
{
	PSW_PARA para = (const PSW_PARA)&sram[0];  // para reflesh by each command

	unsigned int Length = para->uiLength;

	//get ic info from Dfifo
	if(DL_IC_Info(Length))
		return FUNC_FAIL;

// 	SET_BAUDRATE(BR_5MHZ); 	// Move to Config_file.xml
	JTAG_IO_control();

	ClearFifo();

	//g_EnKeepRun=0;
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_readid)
{
	uDWORD uIDCode;

	JTAG_GoTLReset();

	// Reserve for Change Address Mode
//	Spi_4ByteCommand(POWER_OF_2_MODE4B, 1);
//	Spi_4ByteCommand(DEFAULT_ADDR_MODE4B, 1);

	XC3S_Command(IDCODE);
	uIDCode.All = XC3S_ReadDR(LSB, 32, 1);

	WriteSram(VOFS_ID, SwapByte(uIDCode.Words.Word1));
	WriteSram(VOFS_ID+1, SwapByte(uIDCode.Words.Word0));

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_read)
{
	PSW_PARA para = (const PSW_PARA)&sram[0];
	uDWORD u32Data_UL, u32Data_Dev;
	u8 OpCMD[3] = {0x77, 0x32, 0x35 };
	// 0x77: Read Security Register
	// 0x32: Read Sector Protection Register
	// 0x35: Read Sector Lockdown Register

	if (para->usPartitionIndex == 0)
	{
		if (ReadOp()==g_FAIL) return FUNC_FAIL;
	}
	else if (para->usPartitionIndex == 4)
	{
		u32Data_UL.All = 0;

		u32 AddrIndex = para->uiStartAddress;
		u32 RestLen = para->uiLength;	// Page-0 no data, but need
		// Sector Lockdown Register
		Spi_GetStatusReg(); 	// Dummy need
		u32Data_Dev.All = Spi_GetStatusReg();
		u32Data_UL.Bytes.Byte2 = u32Data_Dev.Bytes.Byte2; 	// SR1
		u32Data_UL.Bytes.Byte3 = u32Data_Dev.Bytes.Byte1;	// SR2

		Spi_GetJedecInfo();
		u32Data_Dev.All = Spi_GetJedecInfo();
		u32Data_UL.Bytes.Byte1 = u32Data_Dev.Bytes.Byte0; 	// 0x1: UMC

		Spi_GetData2Fifo(u32Data_UL.Words.Word0, 0);
		Spi_GetData2Fifo(u32Data_UL.Words.Word1, 0);
	}
	else
	{
		Spi_GetRegisters(OpCMD[para->usPartitionIndex-1]);
	}
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_blankcheck)
{
	return FUNC_PASS;	// Mark for Enable..
	PSW_PARA para = (const PSW_PARA)&sram[0];

	if (para->usPartitionIndex == 0)
	{
		if (ReadOp()==g_FAIL) return FUNC_FAIL;
	}
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_verify)
{
	unsigned int crc16=0;

	PSW_PARA para = (const PSW_PARA)&sram[0];


	if (para->usPartitionIndex != 4)
	{
		if (para->usPartitionIndex == 0)
		{
			if (ReadOp()==g_FAIL)
			{
				ReleaseDfifoAuto();
				WriteSram(VOFS_CHECKSUM, 0);
				return FUNC_FAIL;
			}
		}
		else ReleaseDfifo(para->uiLength);
		crc16 = REG_CRC_RESULT;
	}

	WriteSram(VOFS_CHECKSUM, crc16); //option: return crc16 to firmware level

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_erase)
{
	return FUNC_PASS;		// Mark for Enable
	if (EraseOp() == g_FAIL) return FUNC_FAIL;

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_program)
{
	unsigned int crc16=0;
	u32 res = FUNC_PASS;
	PSW_PARA para = (const PSW_PARA)&sram[0];

	switch (para->usPartitionIndex)
	{
	case 0:
		res = ProgramOp();
		if (res == g_FAIL) ReleaseDfifoAuto();	// Auto release Dfifo
		crc16 = REG_CRC_RESULT;
		break;
	case 1: 	// Security Register (OTP)
		break; 	// Mark for Enable
		if (g_EnFlag & 0x1)
		{
			if (Write_SecurityData() == g_FAIL) return FUNC_FAIL;
		}
		else ReleaseDfifo(para->uiLength);
		crc16 = REG_CRC_RESULT;
		break;
	case 2: 	// Sector Protection Register
		if (g_EnFlag & 0x2)
		{
			if (Spi_4ByteCommand(SECTOR_PROTECT_ERASE4B, 1) == g_FAIL) return FUNC_FAIL;
			if (Spi_4ByteCommand(SECTOR_PROTECT_PROGRAM4B, 0) == g_FAIL) return FUNC_FAIL;
		}
		else ReleaseDfifo(para->uiLength);
		crc16 = REG_CRC_RESULT;
		break;
	case 3: 	// Lockdown Register (OTP)
		break; 	// Mark for Enable
		if (g_EnFlag & 0x4)
		{
			if (Spi_4ByteCommand(SECTOR_LOCKDOWN_PROGRAM4B, 0) == g_FAIL) return FUNC_FAIL;
		}
		else ReleaseDfifo(para->uiLength);
		crc16 = REG_CRC_RESULT;
		break;
	case 4: 	// Config, read only
	default:
		break;
	}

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

	/*
	if(para->usPartitionIndex == 1)
	{

		for(int i=0;i<MAX_ERR_MSG_NUM;i+=2)
		{
			Wait_UFifo();
			REG_UFIFO_DATA = (g_msg[i+1]<<8) | g_msg[i];
		}

	}
	*/

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_postinit)
{
	uDWORD u32Data_Dev;
	u32 PgSize;

	JTAG_IO_control();
	Xilinx_WriteSPI_ACCESS();

	Spi_GetStatusReg(); 	// Dummy need
	u32Data_Dev.All = Spi_GetStatusReg();

	if (u32Data_Dev.Bytes.Byte2 & 0x1) gPowerOf2_Mode=1;
	else gPowerOf2_Mode=0;

	PgSize = mbz_ic_info.uiPageSizeInByte;	// Config_file MUST set default address mode

	if (PgSize == 264)
	{
		gDevPageSize = gPowerOf2_Mode? 256: 264;
		gPageAddr = 0;
	}
	if (PgSize == 528)
	{
		gDevPageSize = gPowerOf2_Mode? 512: 528;
		gPageAddr = 1;
	}

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_para)
{
	u16 Discard;
	u32 Len;
	PSW_PARA para = (const PSW_PARA)&sram[0];
	Len = para->uiParameter;

	g_EnFlag = 0;

	ClearFifo();
	REG_CMP_CONTROL = 0x4423;

	// System just Transfer 2-bytes.
	Wait_DFifo();
	g_EnFlag = REG_DFIFO_DATA;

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
	command_postinit,
	command_para,
	0,
	0,
	0,
	command_info
};



