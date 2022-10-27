
#include "dbg.h"
#include "MicroBlazeCore.h"
#include "ic_function.h"
#include "Dedi_para.h"
#include "JTAG_op.h"
//#include "SPI.h"

IC_INFO mbz_ic_info;

void MyJTAG_IO_control(void)
{

//IO function config: 00:GPIO 1x:Buslayer defined
//	IO8		IO7		IO6		IO5		IO4		IO3		IO2		IO1
//	10 		00  	10		00		10		00		10		00
//	TCK				TDO	    DONE   	TMS		TNT_B	TDI		PROG_B
	REG_GPIO_FUNCTION_CONFIG = 0x8888; //set which pin for buslayer or GPIO
//IO inout config: 00:input(HZ) 01:push pull 10:open drain 11:Buslayer defined
//	IO8		IO7		IO6		IO5		IO4		IO3		IO2		IO1
//	11		00		11		00		11		00		11		00
//	TCK				TDO		DONE	TMS		INT_B	TDI		PROG_B
	REG_GPIO_IN_OUT_CONFIG = 0xCCCC;
	// IOx 	00: no function
	// 		01: SCK
	// 		10: SD0
	// 		11: SD1
	// [11] MSB(0)/LSB(1) [11]: MSB
	// [10] SDO_1 OD(0)/PP(1) Output
	// [9]  SDO_0 OD(0)/PP(1) Output
	// [8]  SCK OD(0)/PP(1) Output
	// [7:4] Input Select (IO0=0)
	// [3:2] Input Shift position (tick)
	// [1:0] Clock mode (tick)
	// [IO8]00 [IO6]00 [IO4]00 [IO2]00- 0000 [LSB][SD1][SD0][CLK] [IN]   [IN_t][OUT_t]
	// [SCK]00 [INP]00 [SD1]00 [SD0]00  0000 [MSB][PP] [PP] [PP]  [IO6]  [tick2][HLLH]
	// [01] 00 [00] 00 [11] 00 [10] 00- 0000 [0]  [1]  [1]  [1]   [0101] [10]   [00]
	REG_BUSLAYER_BSW0 = 0x40c80F58;			// LSB
//	JTAG_IO_Init();
}

void Buslayer_Run(void)
{
	u32 ret = 0;

	REG_BUSLAYER_RUN;
	do
	{
		ret = REG_BUSLAYER_BSR0;
	}
	while (!(ret&1));
}

void JTAG_ToRTI(void)
{
	if (g_OnStat==RUN_TEST_IDLE) return;
	// Either from EXITx or Reset
	REG_BUSLAYER_BSW1 = 2;		// 2 pulse
	REG_BUSLAYER_BSW3 = 0x1;	// TMS = 10(LSB)
	REG_BUSLAYER_BSW0 = BSW0_LSB;
	Buslayer_Run();

	g_OnStat = RUN_TEST_IDLE;
}

void JTAG_RTI_DelayClk(u32 ClkCount)
{
	JTAG_ToRTI();

	REG_BUSLAYER_BSW1 = ClkCount;
	REG_BUSLAYER_BSW3 = 0;	    	// TMS = 0 (LSB)
	REG_BUSLAYER_BSW0 = BSW0_DEFAULT;
	Buslayer_Run();
}

void JTAG_GoTLReset(void)
{
	REG_BUSLAYER_BSW1 = 5;				// 5 pulse
	REG_BUSLAYER_BSW3 = 0xff;			// TMS = 11111 (LSB)
	REG_BUSLAYER_BSW0 = BSW0_LSB;		// LSB
	Buslayer_Run();

	g_OnStat = TEST_LOGIC_RESET;
}

void JTAG_ToShift (u32 Tap)
{
	u32 TMS_Data, ret;
	u32 g_TapCount;

	switch(g_OnStat)
	{
	case TEST_LOGIC_RESET:
		g_TapCount = 5;
		TMS_Data = (Tap == SHIFT_IR)? 0xC: 0x4;
		break;
	case EXIT1:
	case EXIT1_DR:
	case EXIT1_IR:
		g_TapCount = 5;
		TMS_Data = (Tap == SHIFT_IR)? 0x1C: 0xC;
		break;
	case RUN_TEST_IDLE:
		g_TapCount = 4;
		TMS_Data = (Tap == SHIFT_IR)? 0xC: 0x4;
		break;
	}

	if (Tap == SHIFT_DR) g_TapCount--;

	REG_BUSLAYER_BSW0 = BSW0_MSB;		// MSB
	REG_BUSLAYER_BSW1 = g_TapCount;
	REG_BUSLAYER_BSW3 = TMS_Data;
	Buslayer_Run();
	g_OnStat = EXIT1;
}

void MyJTAG_Shift(u32 BitMode, u32 EndBit, u32 bit_length, u32 para)
{
	u32 ret = 0;
//	u32 TCLKSaved;

//	TCLKSaved = REG_GPIO_READ;

	if (BitMode == 0) REG_BUSLAYER_BSW0 = BSW0_MSB;	//MSB
	else REG_BUSLAYER_BSW0 = BSW0_LSB;				//LSB

	REG_BUSLAYER_BSW1 = bit_length;
	REG_BUSLAYER_BSW2 = para;
	REG_BUSLAYER_BSW3 = 0;
	if (EndBit == LASTBIT)
	{
		if (BitMode == 0)	//MSB
			REG_BUSLAYER_BSW3 = 0x1;
		else if(BitMode == 1)
			REG_BUSLAYER_BSW3 = 0x1 << (bit_length-1);
	}
	Buslayer_Run();
	REG_BUSLAYER_BSW0 = BSW0_DEFAULT;  	// LSB

//	if (TCLKSaved & 0x02) REG_BUSLAYER_BSW2 = 0xffffffff;
//	else REG_BUSLAYER_BSW2 = 0;

	g_OnStat = EXIT1;
}

void MyJTAG_ShiftIR(u32 BitMode, u32 BitLength, u32 IR_Data)
{
	JTAG_ToShift(SHIFT_IR);
	MyJTAG_Shift(BitMode, LASTBIT, BitLength, IR_Data);

	g_OnStat = EXIT1_IR;
}

void MyJTAG_ShiftDR(u32 BitMode, u32 EndBit, u32 bit_length, u32 DR_Data)
{
	if (g_OnStat != EXIT1_DR) JTAG_ToShift(SHIFT_DR);
	MyJTAG_Shift(BitMode, EndBit, bit_length, DR_Data);
	g_OnStat = EXIT1_DR;
}

u32 XC3S_Command(u32 XJtagCmd)
{
	MyJTAG_ShiftIR(LSB, 6, XJtagCmd);
	return REG_BUSLAYER_BSR1;
}

u32 XC3S_ReadDR(u32 BitMode, u32 BitLen, u32 EndBit)
{
	u32 DR_Data;

	if (g_OnStat != EXIT1_DR) JTAG_ToShift(SHIFT_DR);
	MyJTAG_Shift(BitMode, EndBit, BitLen, 0xffffffff);
	DR_Data = REG_BUSLAYER_BSR1;
	//JTAG_Exit2RTI();
	g_OnStat = EXIT1_DR;

	return DR_Data;
}

void flow_enable(void)
{
	XC3S_Command(ISC_ENABLE);
	MyJTAG_ShiftDR(MSB, LASTBIT, 5, 0);
	JTAG_RTI_DelayClk(SC3SAN_TCKLEN);			// if XC3SAN, Tck_Len = 16
}

void flow_disable(void)
{
	XC3S_Command(ISC_DISABLE);
	JTAG_RTI_DelayClk(SC3SAN_TCKLEN);			// if XC3SAN, Tck_Len = 16
	XC3S_Command(BYPASS);
	MyJTAG_ShiftDR(MSB, LASTBIT, 1, 0);
}
// End of File
