#include "gpio.h"

#include "dbg.h"
#include "MicroBlazeCore.h"
#include "ic_function.h"
#include "Dedi_para.h"
#include "sp_def.h"


//////////////////////////////////////////////////////////////////////////////////
//
//(1)test logic reset<------------------------------------
//      |0                                               |1
//      V                                                |
//(0)run test idle  1--> select dr scan   1-->    select ir scan
//      |            |          |0                       |0
//      |            |          v                        v
//      |            |      capture dr-----          capture ir------
//      |            |          |0      1 |               |0       1|
//      |            |          v         |               v         |
//      |            |  |--->shift dr(0)  |      |---->shift ir(0)  |
//      |            |  |        |1       |      |        |1        |
//      |            |  |        v        v      |        v         V
//      |            |  |     exit1 dr-----      |    exit1 ir-------
//      |            |  |        |0      1|      |       |0      1  |
//      |            |  |        v        |      |       v          |
//      |            |  |   (0)pause dr   |      |   (0)pause ir    |
//      |            |  |        |1       |      |       |1         |
//      |            |  |        v        |      |       v          |
//      |            |  -----exit2 dr     |      ------exit2 ir     |
//      |            |     0    |1        |         0     |1        |
//      |            |          v         |               v         |
//      |            |       updata dr <--|           updata ir <----
//      |            |        |1   |0                  |1   |0
//      |            |<------------|-------------------     |
//      |<-------------------------|------------------------|
//
//////////////////////////////////////////////////////////////////////////////////

IC_INFO info;

void GPIO_Initial(void)
{
	// Set all as inouts
	REG_GPIO_IN_OUT_CONFIG = 0x00000000;
}

void PAR_GPIO_Initial(void)
{

// [15:0] IOx inout config: 00:input(HZ) 01:push pull 10:open drain
//	IO8		IO7		IO6		IO5		IO4		IO3		IO2		IO1
//	00		00		01		01		01		00		01		01
//					NRE		NWE		MMOD 			MCLK	NRST
// [17:16] Address. [91:18] Data: 00:input(HZ) 01:push pull 10:open drain
	REG_GPIO_IN_OUT_CONFIG = 0x00040545; 	// Data: OUT
	REG_GPIO_FORCE = 0;						// All Lo
	REG_GPIO_DATA = 0; 						// Data=O
}

void MCLK_Pulse(u32 FirstState, u32 Count)
{
	u32 i;

	for (i=0; i<Count; i++)
	{
		g_ParGPIOCtrl.Bit.MCLK = FirstState;
		REG_GPIO_FORCE = g_ParGPIOCtrl.All;
		Delayus(1);

		g_ParGPIOCtrl.Bit.MCLK = !FirstState;
		REG_GPIO_FORCE = g_ParGPIOCtrl.All;
		Delayus(1);
	}
}

void EnterProgModeTransition(void)
{
	PAR_GPIO_Initial();
	Delayms(100);

	// Entry Parallel Programmer Mode Transition
	REG_GPIO_DATA = 0;
	Delayus(100);

	// MCLK Cycle Setup

	g_ParGPIOCtrl.All = 0x0000003A; // [1]MCLK, [3]MMOD, [4]NWE, [5]NRE = HI;
	REG_GPIO_DATA = 0x06;
	REG_GPIO_FORCE = g_ParGPIOCtrl.All;
	Delayus(1);

	MCLK_Pulse(HI, 2);

	// NRST Release
	g_ParGPIOCtrl.Bit.NRST = HI;
	REG_GPIO_FORCE = g_ParGPIOCtrl.All;

	MCLK_Pulse(HI, 10);

	// MMOD HOLDTIME_OVER
	g_ParGPIOCtrl.Bit.MMOD = HI;
	REG_GPIO_FORCE = g_ParGPIOCtrl.All;

	MCLK_Pulse(HI, 20);

	Delayus(800);
	// Mode_Transition_Done
	// NRST=1, MCLK=0, MMOD=0; NWE=1; NRE=1
}

u8 ReadAccessByte(void)
{
	uDWORD DWData;

	CLEAR_PORT(PAR_GPIO_NRE);		// Data Output Delay time from Falling Edge of NRE, min 0 ns
	Delayus(2);						// NRE Pulse Width Low, min 1.5 us

	DWData.All = REG_GPIO_DATA;			// <9> Access time from Falling Edge of NRE, max 500 ns
	SET_PORT(PAR_GPIO_NRE);
	Delayus(2);						// NRE Pulse Width High, min 1.5u

	return DWData.Bytes.Byte0;
}

void WriteAccessByte(u8 ByteData)
{

	REG_GPIO_DATA = ByteData;
	Delayus(1);

	CLEAR_PORT(PAR_GPIO_NWE);
	Delayus(2);						// NWE Pulse Width Low, min 1.5 us
	SET_PORT(PAR_GPIO_NWE);
	Delayus(2);
}

u32 WaitingForCommandInput(void)
{
	u32 Timeout;

	Timeout = 1000;
	do
	{
		if (!ReadAccessByte()) return g_SUCCESS;
		else Timeout--;
	} while (Timeout);
	return g_FAIL;
}

u32 WaitungForCommandCompletion(u8 Command)
{
	u32 Timeout;

	Timeout = 1000;
	do
	{
		if ((ReadAccessByte() ^ Command)== 0x80) return g_SUCCESS;
		else Timeout--;
//		Delayus(50);
	} while (1);
	return g_FAIL;
}

u32 SetCommand(u8 Command)
{
	if ((WaitingForCommandInput()) == g_FAIL) return g_FAIL;
	WriteAccessByte(Command);
	return g_SUCCESS;
}

void WriteAddress(u32 Address)
{
	uDWORD uAddr;

	uAddr.All = Address;

	WriteAccessByte(uAddr.Bytes.Byte0);
	WriteAccessByte(uAddr.Bytes.Byte1);
	WriteAccessByte(uAddr.Bytes.Byte2);
}

u32 ReadMem(u32 Address, u32 Length)
{
	u32 i;
	uDWORD uLen, uData;

	uLen.All = Length;

	if (SetCommand(CMD_READ) == g_FAIL) return g_FAIL;
	WriteAddress(Address);
	WriteAccessByte(uLen.Bytes.Byte0);
	if (WaitingForCommandCompletion(CMD_READ) == g_FAIL) return g_FAIL;

	for (i=0; i<uLen.All; i+=4)
	{
		uData.Bytes.Byte0 = ReadAccessByte();
		uData.Bytes.Byte1 = ReadAccessByte();
		uData.Bytes.Byte2 = ReadAccessByte();
		uData.Bytes.Byte3 = ReadAccessByte();
	}
	return g_SUCCESS;
}

u32 WriteData(u32 Address, u32 Length)
{
	u32 i;
	uDWORD uLen, uData;

	uLen.All = Length;
	if (SetCommand(CMD_PROGRAM) == g_FAIL) return g_FAIL;
	WriteAddress(Address);
	WriteAccessByte(uLen.Bytes.Byte0);
	if (WaitingForCommandCompletion(CMD_PROGRAM) == g_FAIL) return g_FAIL;

	for (i=0; i<uLen.All; i+=4)
	{
		WriteAccessByte(uData.Bytes.Byte0);
		WriteAccessByte(uData.Bytes.Byte1);
		WriteAccessByte(uData.Bytes.Byte2);
		WriteAccessByte(uData.Bytes.Byte3);
	}
	return g_SUCCESS;
}

u32 EraseSector(u32 SectorNum)
{
	if (SetCommand(CMD_SECTOR_ERASE) == g_FAIL) return g_FAIL;
	WriteAccessByte(SectorNum);	// SA: Sector Number
	if (WaitingForCommandCompletion(CMD_SECTOR_ERASE) == g_FAIL) return g_FAIL;

	if (ReadAccessByte()) return g_FAIL;
	return g_SUCCESS;					// 0x00: Normal End
}

u32 ContactCheck(u8 CheckValue)
{
	if (SetCommand(CMD_CONTACT_CHECK) == g_FAIL) return g_FAIL;
	WriteAccessByte(CheckValue);
	if (WaitingForCommandCompletion(CMD_CONTACT_CHECK) == g_FAIL) return g_FAIL;

	if (ReadAccessByte() != CheckValue) return g_FAIL;
	return g_SUCCESS;					// 0x00: Normal End
}

// StatusData=0x00: Return Protect Setting Information
// StatusData=0x01: Return Security Lock Information
u32 ReadStatus(u8 StatusData, u8 *StatusResult)
{
	uDWORD uStRes;

	if (SetCommand(CMD_READ_STATUS) == g_FAIL) return g_FAIL;
	WriteAccessByte(StatusData);				// (Select a status)??
	if (WaitingForCommandCompletion(CMD_READ_STATUS) == g_FAIL) return g_FAIL;

	uStRes.Bytes.Byte0 = ReadAccessByte();
	return uStRes.All;
}

u32 SetSecurity(void)
{
	u32 i;
	u8 KC_Data[16];

	if (SetCommand(CMD_KEY_PROGRAM) == g_FAIL) return g_FAIL;
	for (i=0; i<16; i++)
	{
		WriteAccessByte(KC_Data[i]);		// KC0 ~ KC15 KeyCode
	}
	if (WaitingForCommandCompletion(CMD_KEY_PROGRAM) == g_FAIL) return g_FAIL;

	if (ReadAccessByte()) return g_FAIL;	// 0x71: Write Error, 0x74: Exist KC.
	return g_SUCCESS;						// 0x00: Normal End
}

u32 CheckSecurity(void)
{
	u32 i;
	u8 KC_Data[16];

	if (SetCommand(CMD_KEY_CHECK) == g_FAIL) return g_FAIL;
	for (i=0; i<16; i++)
	{
		WriteAccessByte(KC_Data[i]);		// KC0 ~ KC15 KeyCode
	}
	if (WaitingForCommandCompletion(CMD_KEY_CHECK) == g_FAIL) return g_FAIL;

	if (WaitingForCommandInput() == g_FAIL) return g_FAIL;

	if (ReadAccessByte()) return g_FAIL;	// 0x7F: Lock, 0x80: Security not effective
	return g_SUCCESS;						// 0x00: Normal End
}

// End of File
