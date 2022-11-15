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
	BusLayer_Output(60, 0xFFFFFFFF);
	Delayus(100);
}

// Read DP
u32 Read_Tranfer(u32 cmd)
{
	unsigned int i, ACK, R_Data;

	for (i = 0; i < 10; i++)
	{
		SWD_CMD(cmd);
		ACK = SWD_ACK();
		if (ACK == 0x01)	//ACK OK
			break;
	}
	if(i >= 10)
		return FUNC_FAIL;

	R_Data = SWD_RData();
	SWD_Dummy(8);
 	return R_Data;
}

// Write DP
u32 Write_Tranfer(u32 cmd, u32 data)
{
	unsigned int i, ACK;

	for (i = 0; i < 10; i++)
	{
		SWD_CMD(cmd);
		ACK = SWD_ACK();
		if (ACK == 0x01)	//ACK OK
			break;
	}

	if(i >= 10)
		return FUNC_FAIL;

	SWD_WData(data);
	SWD_Dummy(8);

	return FUNC_PASS;
}

// Write AP
u32 Write_Reg(u32 address, u32 Data)
{
//	if (Write_Tranfer(APW_TAR, address)==FUNC_FAIL) return FUNC_FAIL;
//	if (Write_Tranfer(APW_DWR, Data)==FUNC_FAIL) return FUNC_FAIL;
	Write_Tranfer(APW_TAR, address);
	Write_Tranfer(APW_DWR, Data);
}

// Read AP
u32 Read_Reg(u32 address)
{
	Write_Tranfer(APW_TAR, address);
//	Read_Tranfer(DPR_IDCODE);
	Read_Tranfer(APR_DWR);
	return Read_Tranfer(DPR_RDBUFF);
}

u32 InitSequence(void)
{
	unsigned int Init_Data, i;

	for(i = 0; i < 20; i++)
	{
		SWD_IO_control();
		Delayms(10);

		SET_PORT(SWD_SINGLE_RST);
		Delayus(200);						//reset TEST logic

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

//		g_Init_Data = Read_Tranfer(DPR_IDCODE);
//		if((g_Init_Data & 0xffff) == SWDID_TAIL)
		if (mbz_ic_info.uiInit_parameter == Read_Tranfer(DPR_IDCODE))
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
	if(i >= 10)
		return FUNC_FAIL;

	R_Data = SWD_RData_FIFO();
	return R_Data;
}

void Read_To_FIFO(u32 address, u32 cnt)
{
	Write_Tranfer(APW_TAR, address);
//	Read_Tranfer(DPR_IDCODE);			// Read DP
	Read_Tranfer(APR_DWR);			// Discard first data
	for (int i = 1; i < (cnt/4); i++)
		Read_Tranfer_FIFO(APR_DWR);
	Read_Tranfer_FIFO(DPR_RDBUFF);	// Read DP RDBUFF for last data
}

void ResetSwdStatus(void)
{
		//DP-ABORT(W)	0x81 => 0x0000001E
		Write_Tranfer(DPW_ABORT, 0x0000001E);

		//Write DP-CTRL = 0xFC000000
		Write_Tranfer(DPW_CSW, 0x50000000);

		//DP-SEL(W)		0xB1 <= 0x------0-
		Write_Tranfer(DPW_SELECT, 0x00);

		//AP-CSW(W)	0xA3 => auto Plus, DWORD
		Write_Tranfer(APW_CSW, 0x23000012);
		Delayus(10);
		//Read DP-ID =
		Read_Tranfer(DPR_IDCODE);
}

void Halt_CPU(void)
{
	Write_Reg(0xE000EDF0, 0xA05F0003);
}

void Run_CPU(void)
{
	Write_Reg(0xE000EDF0, 0xA05F0000);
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
		Read_Tranfer(DPR_IDCODE);
		Trn_Bit();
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
	PowerSetting(VPP_HV_OFF);

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_bus_reset)
{
	TraceString("\r\nBusRst");
//	PowerSetting(VPP_HV_ON);
//	Delayms(200);
	GPIO_Initialize();
	//g_EnKeepRun=1;
	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_initchip)
{
	// TraceString("\r\nI");
	PSW_PARA para = (const PSW_PARA)&sram[0];
	unsigned int Length = para->uiLength;

	//get ic info from Dfifo
	if(DL_IC_Info(Length)) return FUNC_FAIL;
	ClearFifo();

	PowerSetting(VPP_HV_ON);
//	Delayms(100);

	SWD_IO_control();

	// 3.3V: No Shift, 0x00010004 (5MHz) OK
	// 5V: With Level Shift, at least 0x00010008.
 	SET_BAUDRATE(BR_1MHZ); //BR_115200HZ);  //BR_1MHZ);

	if(InitSequence() == 1)
		return FUNC_FAIL;

	ResetSwdStatus();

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
	u32 value1, value2, value3, value4;

	u32SwdId.All = Read_Tranfer(DPR_IDCODE);

	value1= Read_Reg(0x40000000);		// Debug
//	Write_Reg(0x40000004, 0xA53C0000);
	Delayms(100);
	value2= Read_Reg(0x40000004);		// Debug
//	Write_Reg(0x40004008, 0xA5);
//	Write_Reg(0x40004000, 0xC3A50000);
	value3= Read_Reg(0x40000008);		// Debug

	value4= Read_Reg(0x4000000C);		// Debug
	u32 value5= Read_Reg(0x40000010);		// Debug
	u32 value6= Read_Reg(0x40000014);		// Debug
	u32 value7= Read_Reg(0x40000018);		// Debug
	u32 value8= Read_Reg(0x4000001C);		// Debug
	u32 value9= Read_Reg(0x40000020);		// Debug
	u32 valueA= Read_Reg(0x40000024);		// Debug
	u32 valueB= Read_Reg(0x40000028);		// Debug
	u32 valueC= Read_Reg(0x4000002C);		// Debug

	u32 valueD= Read_Reg(0x40000040);		// Debug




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

	// Erase/ Program Enable
	Write_Reg(FIFEWEN, 0x294B);
	Write_Reg(FIFEWEN, 0x294B);
	u32 v1 = Read_Reg(FIFEWEN);

	Delayms(1);

	while (RestLen)
	{

		DoingLen = MIN (RestLen, DoingLen);

		// SW protection: Start Address
		Write_Reg(FISPROSTR, AddrIndex);
		Delayus(30);

//		u32 v2 = Read_Reg(FISPROSTR);
		// SW protection: End Address
		Write_Reg(FISPROEND, AddrIndex+DoingLen);
		Delayus(30);
//		u32 v3 = Read_Reg(FISPROSTR);

		// Block Start Address
		Write_Reg(FIPEADR, AddrIndex);
		Delayus(30);
//		u32 v4 = Read_Reg(FISPROSTR);

		// Erase mode + Run
		Write_Reg(FIFWCNT, 0x3);
//		u32 v5 = Read_Reg(FISPROSTR);

		for (t=0; t<timeout; t++)
		{
			Delayus(30);
			if (!(Read_Reg(FIFMON) & WBUSY_MASK)) break;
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
	u32 crc16, Res=0;

	cmd = ReadSram(VOFS_COMMAND);
	DoingLen = 0x400; // 0x1000 (Sector = 4KB)
	AddrIndex = para->uiStartAddress;
	RestLen = para->uiLength;

	if(cmd == VCMD_VERIFY)			// Default: DFIFO HEMPTY. Is not suitable.
		REG_CMP_CONTROL = 0x4422; 	// Enable Compare check 0xFF, Enable CRC, DFIFO EMPTY

	while (RestLen)
	{
		Write_Reg(WDTCLR, 0xA5);	// Clear WDT counter
		DoingLen = MIN (RestLen, DoingLen);

		Read_To_FIFO(AddrIndex, DoingLen);

		ProcessBar(AddrIndex);
		Delayms(10);

		RestLen -= DoingLen;
		AddrIndex += DoingLen;

		if(cmd == VCMD_BLANK_CHECK)
		{
			if ((Res = REG_CMP_RESULT) & 0x4000)
				return FUNC_FAIL;
		}
		if(cmd == VCMD_VERIFY)
		{
			if(Res = REG_CMP_RESULT)
			{
//				ReleaseDfifo(RestLen);
				return FUNC_FAIL;
			}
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
//	Write_Reg(FIFEWEN, 0x294B);;		//++
	Delayms(2);

	while (RestLen)
	{
		DoingLen = MIN (RestLen, DoingLen);

		Write_Reg(WDTCLR, 0xA5);	// Clear WDT counter
		// 0x294B Erase/Program Enable
		Write_Reg(FIFEWEN, 0x294B);;		//++

		// SW Protection: Start address
		Write_Reg(FISPROSTR, AddrIndex);

		// SW Protection: End address
		Write_Reg(FISPROEND, AddrIndex+DoingLen);

		for (i=0; i<DoingLen; i+=8)
		{
			Write_Reg(FIPEADR, AddrIndex+i);

			// Lower 4-bytes data
			Wait_DFifo();
			u32Data.Words.Word0 = REG_DFIFO_DATA;
			Wait_DFifo();
			u32Data.Words.Word1 = REG_DFIFO_DATA;
//			if (Write_Reg(FIWDATA0, u32Data.All)==FUNC_FAIL)
//				return FUNC_FAIL;
			Write_Reg(FIWDATA0, u32Data.All);
			// Upper 4-bytes data
			Wait_DFifo();
			u32Data.Words.Word0 = REG_DFIFO_DATA;
			Wait_DFifo();
			u32Data.Words.Word1 = REG_DFIFO_DATA;
//			if (Write_Reg(FIWDATA1, u32Data.All)==FUNC_FAIL)
//				return FUNC_FAIL;
			Write_Reg(FIWDATA1, u32Data.All);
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

//	Run_CPU();

	return FUNC_PASS;
}

static int PROCESS_DECLARE(command_unlock)
{
	u32 i;
	uDWORD u32Data;
	u32 g_KEYCODE_Addr[4] = {
		KEYCODE0_ADDR, KEYCODE1_ADDR, KEYCODE2_ADDR, KEYCODE3_ADDR
	};
//	return FUNC_PASS;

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

