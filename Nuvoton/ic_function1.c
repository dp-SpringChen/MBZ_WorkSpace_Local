#include "dbg.h"
#include "string.h"
#include "ic_function.h"
#include "MicroBlazeCore.h"
#include "Dedi_para.h"
#include "version.h"
#include "sp_def.h"
#include "LSI.h"

#define ENG_DEBUG
#define MAX_ERR_MSG_NUM 64

extern const IC_INFO mbz_ic_info;

char g_msg[MAX_ERR_MSG_NUM];

#define MIN(a,b)    (((a) < (b)) ? (a) : (b))
#define MBZ_BUS_VER 0x100  // please get from your bus

void SWD_LineReset()
{
	MyBusLayer_Output(60, 0xFFFFFFFF);
	Delayus(100);
}

u32 Read_Tranfer(u32 cmd)
{
	unsigned int i, ACK, R_Data;

	for (i = 0; i < 100; i++)
	{
		MySWD_CMD(cmd);
		ACK = MySWD_ACK();
		if (ACK == 0x01)	//ACK OK
			break;
	}
	if(i == 100)
		return FUNC_FAIL;

	R_Data = MySWD_RData();
	MySWD_Dummy(8);
 	return R_Data;
}

u32 Write_Tranfer(u32 cmd, u32 data)
{
	unsigned int i, ACK;

	for (i = 0; i < 100; i++)
	{
		MySWD_CMD(cmd);
		ACK = MySWD_ACK();
		if (ACK == 0x01)	//ACK OK
			break;
	}

	if(i == 100)
		return FUNC_FAIL;

	MySWD_WData(data);
//	MySWD_Dummy(8);		// Can be discard.
	return FUNC_PASS;
}

u32 Write_Reg(u32 address, u32 Data)
{
	Write_Tranfer(0x8B, address);
	Write_Tranfer(0xBB, Data);
}

u32 Read_Reg(u32 address)
{
	Write_Tranfer(0x8B, address);
	Read_Tranfer(0xA5);
	Read_Tranfer(0x9F);
	return Read_Tranfer(0xBD);
}

u32 InitSequence(void)
{
	unsigned int Init_Data, i;

	for(i = 0; i < 20; i++)
	{
		SWD_IO_control();
		Delayms(100);

		SET_PORT(SWD_SINGLE_RST);
		Delayms(10);						//reset TEST logic

		CLEAR_PORT(SWD_SINGLE_RST);
		Delayus(100);

		SET_PORT(SWD_SINGLE_RST);
		Delayus(200);

		BusLayer_Output(0,0);
		Delayus(200);

		BusLayer_Output(0,1);
		Delayus(200);

		SWD_IO_control();
		MyJTAGToSWD();

		g_Init_Data = Read_Tranfer(0xA5);
		if((g_Init_Data & 0xffff) == SWDID_TAIL)
			return FUNC_PASS;
	}
	return FUNC_FAIL;
}


u32 Read_Tranfer_FIFO(u32 cmd)
{
	unsigned int i, ACK, R_Data;
	for (i = 0; i < 10; i++)
	{
		SWD_CMD(cmd);
		ACK = SWD_ACK();
		if (ACK == 0x01)	//ACK OK
			break;
	}
	if(i == 10)
		return FUNC_FAIL;

	R_Data = SWD_RData_FIFO();
	return R_Data;
}

void Read_To_FIFO(u32 address, u32 cnt)
{
	Write_Tranfer(0x8B, address);
	Read_Tranfer(0xA5);			// Read DP
	Read_Tranfer(0x9F);			// Discard first data
	for (int i = 1; i < (cnt/4); i++)
		Read_Tranfer_FIFO(0x9F);
	Read_Tranfer_FIFO(0xBD);	// Read DP RDBUFF for last data
}

void ResetSwdStatus(void)
{

	u32 v1;

	if (g_Init_Data == SWDID_M7)
	{
		//DP-ABORT(W)	0x81 => 0x0000001E
		Write_Tranfer(0x81, 0x0000001E);

		//Write DP-CTRL = 0xFC000000
		Write_Tranfer(0xA9, 0x50000000);

		//DP-SEL(W)		0xB1 <= 0x------0-
		Write_Tranfer(0xB1, 0);

		//AP-CSW(W)	0xA3 => auto Plus, DWORD
		Write_Tranfer(0xA3, 0x23000012);
		Delayus(10);
		//Read DP-ID =
		Read_Tranfer(0xA5);

		v1 = Read_Reg(0xE000EF94);
	}

#ifdef Backup

	if (g_Init_Data == SWDID_M7)
	{
		//DP-ABORT(W)	0x81 => 0x0000001E
		Write_Tranfer(0x81, 0x0000001E);

		//Write DP-CTRL = 0xFC000000
		Write_Tranfer(0xA9, 0x50000000);

		//DP-SEL(W)		0xB1 <= 0x------0-
		Write_Tranfer(0xB1, 0);

		//AP-CSW(W)	0xA3 => auto Plus, DWORD
		Write_Tranfer(0xA3, 0x23000012);
		Delayus(10);
		//Read DP-ID =
		Read_Tranfer(0xA5);

		v1 = Read_Reg(0xE000EF94);
	}

#endif

	if (g_Init_Data == SWDID_M4)
	{
		//DP-ABORT(W)	0x81 => 0x0000001E
		Write_Tranfer(0x81, 0x0000001E);

		//Write DP-CTRL = 0xFC000000
		Write_Tranfer(0xA9, 0x50000001);

		//DP-SEL(W)		0xB1 <= 0x------0-
		Write_Tranfer(0xB1, 0x00);

		//AP-CSW(W)	0xA3 => auto Plus, DWORD
		Write_Tranfer(0xA3, 0x23000012);
		Delayus(10);
		//Read DP-ID =
		Read_Tranfer(0xA5);
	}
}

void ProcessBar(u32 AddrIndex)
{
	WriteSram(VOFS_LAST_SUCCESS_L, AddrIndex&0xFFFF);
	WriteSram(VOFS_LAST_SUCCESS_H, AddrIndex>>16);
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
	// TestOp();
#endif
}

void SpecialKeepRunFunction(unsigned char* flag)
{
	if(*flag)
	{
		Read_Tranfer(0xA5);
		MyTrn_Bit();
//		TraceString("\r\nKeepRun");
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

void DisplayICInfo()
{
	TraceHex32(mbz_ic_info.uiPageSizeInByte);
	TraceHex32(mbz_ic_info.uiInit_parameter);
	TraceHex32(mbz_ic_info.uiProgramParameter);
	TraceHex32(mbz_ic_info.uiReadParameter);
}

static int PROCESS_DECLARE(command_vec_reset)
{
//	TraceString("\r\nVecRst");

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
	// TraceString("\r\nI");
	PSW_PARA para = (const PSW_PARA)&sram[0];
	unsigned int Length = para->uiLength;

	SWD_IO_control();

	// 3.3V: No Shift, 0x00010004 (5MHz) OK
	// 5V: With Level Shift, at least 0x00010008.
 	SET_BAUDRATE(BR_2MHZ);  //BR_1MHZ);

	//get ic info from Dfifo
	if(DL_IC_Info(Length)) return FUNC_FAIL;
	ClearFifo();

	if(InitSequence() == 1)
		return FUNC_FAIL;

	ResetSwdStatus();

/*
	Read_Tranfer(0xA5);
	Delayms(250);
	Read_Tranfer(0xA5);
	Delayms(250);
	Read_Tranfer(0xA5);
	Delayms(350);
	Read_Tranfer(0xA5);
	Delayms(350);
	Read_Tranfer(0xA5);
	Delayms(600);
	Read_Tranfer(0xA5);
	Delayms(400);
	Read_Tranfer(0xA5);
*/
//	g_EnKeepRun=1;

//	TraceString("\r\nic_info backup ok, len = ");TraceHex32(Length);

//	DisplayICInfo();
//	ErrMessage("hello world");
	//g_EnKeepRun=0;
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_readid)
{
	uDWORD u32SwdId;

	u32SwdId.All = Read_Tranfer(0xA5);

//	SWD_LineReset();
	u32 value1= Read_Reg(0xE000EFA0);		// Debug

//	Read_Tranfer(0x81);
//	u32 value2= Read_Reg(FIPEADR);		// Debug
//	u32 value3= Read_Reg(0x4001C028);		// Debug
//	u32 value4= Read_Reg(0x4001C02C);		// Debug
//	u32 value5= Read_Reg(0x0087EFE0);		// Debug
//	u32 value6= Read_Reg(0x0087EFE4);		// Debug
//	u32 value7= Read_Reg(0x0087EFE8);		// Debug
//	u32 value8= Read_Reg(0x0087EFEc);		// Debug



	WriteSram(VOFS_ID, u32SwdId.Words.Word0);
	WriteSram(VOFS_ID+1, u32SwdId.Words.Word1);

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_blankcheck)
{
//	TraceString("\r\nB");

//	Delayms(mbz_ic_info.uiEraseParameter);
//	TraceString("\r\nB Finish");
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_verify)
{
//	TraceString("\r\nV");

//	TraceString("\r\nCRC=");TraceHex32(crc16);
//	TraceString("\r\nV Finish");
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_erase)
{
//	TraceString("\r\nE");
//	Delayms(mbz_ic_info.uiEraseParameter);

	PSW_PARA para = (const PSW_PARA)&sram[0];
	u32 t;
	u32 RestLen;
	u32 AddrIndex;
	u32 DoingLen;
	u32 timeout = 100;

	AddrIndex = para->uiStartAddress;
	RestLen = para->uiLength;
	DoingLen = 0x1000;		// sector = 4KB
//	SWD_LineReset();
	// Erase/ Program Enable
	Write_Reg(FIFEWEN, 0x294B);
//	u32 v1 = Read_Reg(FISPROSTR);

	while (RestLen)
	{
		DoingLen = MIN (RestLen, DoingLen);

		// SW protection: Start Address
		Write_Reg(FISPROSTR, AddrIndex);
//		u32 v2 = Read_Reg(FISPROSTR);
		// SW protection: End Address
		Write_Reg(FISPROEND, AddrIndex+DoingLen);
//		u32 v3 = Read_Reg(FISPROSTR);

		// Block Start Address
		Write_Reg(FIPEADR, AddrIndex);
//		u32 v4 = Read_Reg(FISPROSTR);

		// Erase mode + Run
		Write_Reg(FIFWCNT, 0x3);
//		u32 v5 = Read_Reg(FISPROSTR);

		for (t=0; t<timeout; t++)
		{
			if (!(Read_Reg(FIFMON) & WBUSY_MASK)) break;
//			Delayms(1);
		}
		if (t >= timeout)
			return FUNC_FAIL;

		ProcessBar(AddrIndex);

		RestLen -= DoingLen;
		AddrIndex += DoingLen;
	}

	Write_Reg(FIFEWEN, 0x2900);

//	TraceString("\r\nE Finish");
//	ErrMessage("erase fail");
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_read)
{
//	TraceString("\r\nR");

	PSW_PARA para = (const PSW_PARA)&sram[0];
	u32 RestLen, AddrIndex, DoingLen;
	u32 cmd;
	u32 i;
	u32 crc16, VerRes=0;

	cmd = ReadSram(VOFS_COMMAND);
	DoingLen = 0x1000; // 0x1000 (Sector = 4KB)
	AddrIndex = para->uiStartAddress;
	RestLen = para->uiLength;

	if(cmd == VCMD_VERIFY)			// Default: DFIFO HEMPTY. Is not suitable.
		REG_CMP_CONTROL = 0x4422; 	// Enable Compare check 0xFF, Enable CRC, DFIFO EMPTY

	while (RestLen)
	{
		DoingLen = MIN (RestLen, DoingLen);
//		SWD_LineReset();
		if (cmd == VCMD_READ)
			Read_To_FIFO(AddrIndex, DoingLen);
		if (cmd == VCMD_BLANK_CHECK)
		{
			for (i=0; i<DoingLen; i+=4)
			{
				Write_Tranfer(0x8B, AddrIndex+i);
				Read_Tranfer(0xA5);
				Read_Tranfer(0x9F);
				if (Read_Tranfer(0xBD) != 0xffffffff)
					return FUNC_FAIL;
			}
		}
		if(cmd == VCMD_VERIFY)
		{
			Read_To_FIFO(AddrIndex, DoingLen);
			VerRes = REG_CMP_RESULT;
		}

		ProcessBar(AddrIndex);
		Delayms(10);

		RestLen -= DoingLen;
		AddrIndex += DoingLen;
		if(VerRes)
		{
			ReleaseDfifo(RestLen);
			return FUNC_FAIL;
		}
	}
	crc16 = REG_CRC_RESULT;

	if(	para->uiParameter) crc16 = 0;
	WriteSram(VOFS_CHECKSUM, crc16); //option: return crc16 to firmware level

//	ErrMessage("Read ok");
//	TraceString("\r\nR Finish");
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_program)
{
//	TraceString("\r\nP");

	PSW_PARA para = (const PSW_PARA)&sram[0];
	u32 crc16;
	u32 i, t;
	u32 RestLen, AddrIndex, DoingLen;
	uDWORD u32Data;
	u32 timeout = 100;

	if(	para->uiParameter)
	{
		ReleaseDfifo(para->uiParameter);
		WriteSram(VOFS_CHECKSUM, 0);
		return FUNC_PASS;
	}
	AddrIndex = para->uiStartAddress;
	RestLen = para->uiLength;
	DoingLen = 0x1000;		// sector = 4KB

	// 0x294B Erase/Program Enable
	Write_Reg(FIFEWEN, 0x294B);;		//++
	Delayms(2);

	while (RestLen)
	{
		DoingLen = MIN (RestLen, DoingLen);

		// 0x294B Erase/Program Enable
//		Write_Reg(FIFEWEN, 0x294B);;		//++
//		Delayms(2);
		// SW Protection: Start address
		Write_Reg(FISPROSTR, AddrIndex);

		// SW Protection: End address
		Write_Reg(FISPROEND, AddrIndex+DoingLen);
		Delayus(10);
		for (i=0; i<DoingLen; i+=8)
		{
			Write_Reg(FIPEADR, AddrIndex+i);
			Delayus(10);

			// Lower 4-bytes data
			Wait_DFifo();
			u32Data.Words.Word0 = REG_DFIFO_DATA;
			Wait_DFifo();
			u32Data.Words.Word1 = REG_DFIFO_DATA;
			if (Write_Reg(FIWDATA0, u32Data.All)==FUNC_FAIL)
				return FUNC_FAIL;

			// Upper 4-bytes data
			Wait_DFifo();
			u32Data.Words.Word0 = REG_DFIFO_DATA;
			Wait_DFifo();
			u32Data.Words.Word1 = REG_DFIFO_DATA;
			if (Write_Reg(FIWDATA1, u32Data.All)==FUNC_FAIL)
				return FUNC_FAIL;

			// Program mode + Run
			Write_Reg(FIFWCNT, 0x1);
			Delayus(10);

			for (t=0; t<timeout; t++)
			{
				if (!(Read_Reg(FIFMON) & WBUSY_MASK)) break;
				Delayus(1);
			}
			if (t >= timeout)
				return FUNC_FAIL;
		}
		if (AddrIndex >= 0x08005000)
			Delayus(10);
		ProcessBar(AddrIndex);
		RestLen -= DoingLen;
		AddrIndex += DoingLen;

	}
	// 0x29[Not 0x4B] Erase/Program Disable
	Write_Reg(FIFEWEN, 0x2900);		//--

	crc16 = REG_CRC_RESULT;
	WriteSram(VOFS_CHECKSUM, crc16); //option: return crc16 to firmware level

//	TraceString("\r\nCRC=");TraceHex32(crc16);
//	TraceString("\r\nP Finish");

	//PowerSetting(VCC_ON | VPP_HV_ON);
//	VddOff();
//	Delayms(500);
//	VddOn();
//	Delayms(500);

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_unlock)
{
	u32 i;
	uDWORD u32Data;
	u32 g_KEYCODE_Addr[4] = {
		KEYCODE0_ADDR, KEYCODE1_ADDR, KEYCODE2_ADDR, KEYCODE3_ADDR
	};
	return FUNC_PASS;

	ClearFifo();
	// Set dFIFO
	REG_CMP_CONTROL = 0x4423;

	for (i=0; i<KEYCODE_SIZE; i++)
	{
		Wait_DFifo();
		u32Data.Words.Word0 = REG_DFIFO_DATA;
		Wait_DFifo();
		u32Data.Words.Word1 = REG_DFIFO_DATA;
		Write_Reg(g_KEYCODE_Addr[i], u32Data.All);
		g_Keycode[i] = u32Data.All;
	}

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
	command_unlock,		//VCMD_UNLOCK
	command_erase,		//VCMD_ERASE
	command_read,	//VCMD_BLANK_CHECK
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

// End of file

