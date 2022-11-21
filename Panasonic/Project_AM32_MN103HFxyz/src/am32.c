/*
 * am32.c
 *
 *  Created on: 2022¦~3¤ë18¤é
 *      Author: Spring.Chen
 */
#include "am32.h"
#include "103HFxyM.h"
#include "MicroBlazeCore.h"
#include "Dedi_para.h"
#include "ic_function.h"

extern unsigned short sram[16];

void BusLayer_Run(void)
{
	REG_BUSLAYER_RUN;
	do
	{
	} while (!(REG_BUSLAYER_BSR0 & 1));
}

void GPIO_Initialize1(void)
{
	REG_GPIO_FUNCTION_CONFIG = 0x0000;

	// [00] [IN] [IN] [IN] 0000 0000
	// [00] [00] [00] [00] 0000 0000
	REG_GPIO_IN_OUT_CONFIG = 0x0000;
}

void AM32IO_Initialize(void)
{
	REG_GPIO_FUNCTION_CONFIG = 0x0000;

	// [00] [PP] [PP] [PP] 0000 0000
	// [00] [01] [01] [01] 0000 0000
	REG_GPIO_IN_OUT_CONFIG = 0x1500;

	// Initial signals level
	SET_PORT(AM32_SDATA);
	SET_PORT(AM32_SCLK);
	SET_PORT(AM32_NRST);
}

// Mode Transition Procedure
// 1. Drive the external pins NRST and SCLK at Low, and drive the external pin SDATA at High.
// 	  (or first drive NRST at Low, then drive SCLK at Low)
// 2. Insert >500ms to release (or High drive) of the NRST pin.
// 3. Insert >500ms to drive the SDATA and SCLK pins at High.
void ModeTrasition_INIT(void)
{
	AM32IO_Initialize();
	Delayms(20);

	CLEAR_PORT(AM32_NRST);
	CLEAR_PORT(AM32_SCLK);
	Delayms(550);

	SET_PORT(AM32_NRST);
	Delayms(550);

	SET_PORT(AM32_SCLK);
	Delayms(5);
}

void AM32_GPIO_Initialize(void)
{
	// Set which pin for buslayer or GPIO
	// FUNCTION CONFIG:
	// IO7: AM32_NRST, 		GPIO, 		Output, PP
	// IO6:	AM32_SCLK,   	Buslayer, 	Output, PP
	// IO5: AM32_SDATA,		Buslayer, 	Output, PP/ Input
	// IO4: AM32_EXTRG0, 	GPIO, 		Input   (Reserved)

	// IOx 	00: GPIO
	// 		01: Shifter function IO
	// 		10: BusLayer defined function
	// 		11: BusLayer defined function
	// [00][IO7][IO6][IO5] 0000 0000
	// [00] [IO] [BL] [BL] 0000 0000
	// [00] [00] [10] [10] 0000 0000
	REG_GPIO_FUNCTION_CONFIG = 0x0A00;

	// IOx	00: input (HZ, default)
	//		01: push pull output
	// 		10: open drain output
	// 		11: Buslayer defined
	// [00][IO7][IO6][IO5] 0000 0000
	// [00] [PP] [BL] [BL] 0000 0000
	// [00] [01] [11] [11] 0000 0000
	REG_GPIO_IN_OUT_CONFIG = 0x1F00;

	REG_BUSLAYER_BSW0 = AM32_BSW0_SEND_MODE;  // SDATA: Output

//	SET_BAUDRATE(BR_5000000HZ); // v101: move setting to config_file.xml/NuProgPlusTiming="0x4"
}

// dummy bits: cnt: 1~32
void DummyBits(u8 cnt)
{
	REG_BUSLAYER_BSW1 = cnt;
	REG_BUSLAYER_BSW2 = 0xffffffff;

	BusLayer_Run();
}

void io_Send_NoSame_PK(u8 flag, u8 ir)
{
	if (flag == AM32_RD) g_NoSame.all = 0x804;
	else g_NoSame.all = 0x800; // Write
	g_NoSame.bit.ADDR8 = ir;

	REG_BUSLAYER_BSW1 = 12;
	REG_BUSLAYER_BSW2 = g_NoSame.all;

	BusLayer_Run();
}

void io_Send_Data_PK(u32 data32, u8 flag)
{
	REG_BUSLAYER_BSW1 = 32;
	REG_BUSLAYER_BSW2 = data32;

	BusLayer_Run();

	// Dummy2
	REG_BUSLAYER_BSW1 = 1;
	REG_BUSLAYER_BSW2 = 0xffffffff;

	BusLayer_Run();

	if (flag == WithACK)
	{
//		REG_BUSLAYER_BSW0 = AM32_BSW0_READ_MODE;  // SDATA: Input
		// ACK0+ACK1+Dummy3
		REG_BUSLAYER_BSW1 = 3;
		REG_BUSLAYER_BSW2 = 0xffffffff;

		BusLayer_Run();
	}
//	REG_BUSLAYER_BSW0 = AM32_BSW0_SEND_MODE;  // SDATA: Output
//	SET_PORT(AM32_SDATA);
}

u32 io_Read_data_PK(u8 flag)
{
	u32 data32;

	REG_BUSLAYER_BSW0 = AM32_BSW0_READ_MODE;  // SDATA: Input

	REG_BUSLAYER_BSW1 = 32;
	REG_BUSLAYER_BSW2 = 0xffffffff;

	BusLayer_Run();
	data32 = REG_BUSLAYER_BSR1;

	// Dummy2
	REG_BUSLAYER_BSW1 = 1;
	REG_BUSLAYER_BSW2 = 0xffffffff;

	BusLayer_Run();

	if (flag == WithACK)
	{
		// ACK0 + ACK1 + Dummy3
		REG_BUSLAYER_BSW1 = 3;
		REG_BUSLAYER_BSW2 = 0xffffffff;

		BusLayer_Run();
	}

	REG_BUSLAYER_BSW0 = AM32_BSW0_SEND_MODE;  // SDATA: Output

	return data32;
}

void SetAuthCode(void)
{
	u32 i, DR_Data32;

	for (i=0; i<128; i++)
	{
		if (g_Keycode[i/32] & gBitMask[i%32])
		{
//			data[i] = gBitMask[gAuthBitPos[i]];
			DR_Data32 = gBitMask[gAuthBitPos[i]];
		}
		else DR_Data32 = 0;
		SendIR_Data(g_AuthIR[i], DR_Data32);
	}
}

u32 AuthCheck(void)
{
	u32 i, LockCheck;
	u32 timeout = 1000;

	g_SecurityState = LOCK;
	SendIR_Data(0x01, 0x01000000);
	LockCheck = ReadIR_Data(0x20);
	if (LockCheck != 0x81)
	{
		if (LockCheck != 0x5a) return FUNC_FAIL;  // Abnormal End
//		g_databuf[3] = 0x1234;   // Normal, Un-protected
		else g_SecurityState = UNLOCK;
	}
	else
	{
		SendIR_Data(0x01, 0x02000000);
		for (i=0; i<timeout; i++)
		{
			if ((LockCheck = ReadIR_Data(0x20)) == 0x1)
			{
//				g_databuf[3] = 0x5678; // Unlock -Protected processing
				SendIR_Data(0x01, 0x01000000);
				SendIR_Data(0x55, 0x00000000);
				SendIR_Data(0x55, 0x00000000);
				SetAuthCode();
				break;
			}
			Delayms(1);
		}
		if (i==timeout)
		{
			SendIR_Data(0x01, 0x00000000);
			return FUNC_FAIL;
		}
		for (i=0; i<timeout; i++)
		{
			if ((LockCheck = ReadIR_Data(0x20)) == 0x5a)
			{
				g_SecurityState = UNLOCK;
//				g_databuf[3] = 0xabcd;	// Unlock Protected success.
				break;
			}
			Delayms(1);
		}
		if (i==timeout)
		{
			SendIR_Data(0x01, 0x00000000);
			return FUNC_FAIL;  // Unlock Protected, but timeout, Abnormal
		}
	}
	SendIR_Data(0x01, 0x00000000);
	return FUNC_PASS;
}

void InsertTrap(void)
{
	SendIR_Data(INNER, 0x0E000000);
//	g_data32 = ReadIR_Data(0x1);		// Should be 0x0e0e0e0e
	SendIR_Data(OCDCW, 0x0);
	SendIR_Data(OCDCR, 0x01234567);
	SendIR_Data(RACSR, 0x89ABCDEF);
	SendIR_Data(INNER, 0x0);
}

u32 Chk_AM32_Ready(void)
{
//	g_result = ReadIR_Data (IDCODE);
	if (!(ReadIR_Data (IDCODE) & 0x65)) return FUNC_FAIL;

	InsertTrap();  	// Separate in trap Spec. doc.

	if (AuthCheck() == FUNC_FAIL) return FUNC_FAIL;

//	g_result1 = ReadIR_Data (OCDCR);
	if (!(ReadIR_Data (OCDCR) & 0x20)) return FUNC_FAIL;

//	g_result2 = ReadIR_Data (OCDSR);
	if (!(ReadIR_Data (OCDSR) & 0x81)) return FUNC_FAIL;

	return FUNC_PASS;
}

void Set_ReadFlash(u32 addr32)
{
	SendIR_Data(SVCCW, 0x001f0000);
	SendIR_Data(SVCOP1W, addr32);
}

u32 Read_FlashData(void)
{
	u32 data32;

	data32 = ReadIR_Data_wACK(SVCOUTFRIR);

	return data32;
}

void SendIR_Data(u8 Ir8, u32 Data32)
{
	io_Send_NoSame_PK(AM32_WR, Ir8);
	io_Send_Data_PK (Data32, !WithACK);
}

void SendIR_Data_wACK(u8 Ir8, u32 Data32)
{
	io_Send_NoSame_PK(AM32_WR, Ir8);
	io_Send_Data_PK (Data32, WithACK);
}

u32 ReadIR_Data(u8 Ir8)
{
	io_Send_NoSame_PK(AM32_RD, Ir8);
	return io_Read_data_PK (!WithACK);
}

u32 ReadIR_Data_wACK(u8 Ir8)
{
	io_Send_NoSame_PK(AM32_RD, Ir8);
	return io_Read_data_PK (WithACK);
}

u32 ReadReg(u32 addr32)
{
	u32 data32;

	SendIR_Data(SVCCW, 0x001f0000);
//	data32 = ReadIR_Data (SVCCR); 	// Read back value

	SendIR_Data(SVCOP1W, addr32);
	data32 = ReadIR_Data_wACK (SVCOUTFRIR);

	return data32;
}

void SendReg(u32 addr32, u32 data32)
{
	SendIR_Data(SVCCW, 0x001e0000);
	SendIR_Data(SVCOP1W, addr32);
	SendIR_Data_wACK(SVCOP2FIWR, data32);
}

void ProcessBar(u32 AddrIndex)
{
	WriteSram(VOFS_LAST_SUCCESS_L, AddrIndex&0xFFFF);
	WriteSram(VOFS_LAST_SUCCESS_H, AddrIndex>>16);
}

void Get_OpPara(void)
{
	PSW_PARA para = (const PSW_PARA)&sram[0];

	g_cmd = ReadSram(VOFS_COMMAND);

	g_uiStartAddress = para->uiStartAddress;
	g_uiLength = para->uiLength;
	g_uiParameter = para->uiParameter;
	g_usPartitionIndex = para->usPartitionIndex;
}

u32 ReadOp(void)
{
	u32 i, cmd;
	uDWORD data32;
	u32 StartAddress32, Length32;

	Get_OpPara();
	StartAddress32 = g_uiStartAddress;
	Length32 = g_uiLength;
	cmd = g_cmd;

	if (cmd == VCMD_READ) REG_CMP_CONTROL = 0x0010;
	if (cmd == VCMD_VERIFY) REG_CMP_CONTROL = 0x422;

	Set_ReadFlash(StartAddress32);
	for (i=0; i<Length32; i+=4)
	{
		if (cmd == VCMD_READ)
		{
			data32.All = Read_FlashData();
			Wait_UFifo();
			REG_UFIFO_DATA = data32.Words.Word0;
			Wait_UFifo();
			REG_UFIFO_DATA = data32.Words.Word1;
		}
		if (cmd == VCMD_VERIFY)
		{
			Wait_DFifo();
			data32.Words.Word0 = REG_DFIFO_DATA;
			Wait_DFifo();
			data32.Words.Word1 = REG_DFIFO_DATA;
			if (Read_FlashData() != data32.All)
			{
				ReleaseDfifo(Length32-(i+4));
				return FUNC_FAIL;
			}
		}
		if (cmd == VCMD_BLANK_CHECK)
		{
			if (Read_FlashData() != 0xffffffff)
			{
				return FUNC_FAIL;
			}
		}
		Delayus(5);
	}
	return FUNC_PASS;
}

u32 ProgramOp(void)
{
	uDWORD data32;
	u32 i, j, bz_stat, res;
	u32 rdseg;
	u32 addr_index;
	u32 allreadlen;
	u32 timeout = 100;
	u32 block_size;

	Get_OpPara();
	allreadlen = g_uiLength;
	addr_index = g_uiStartAddress;

	// Set dFIFO
	REG_CMP_CONTROL = 0x422;

	// 0x294B Erase/Program Enable
	SendReg(FIFEWEN, 0x294B);
//	g_databuf[3] = ReadReg(FIFEWEN);
	res = FUNC_PASS;

	rdseg = 0x1000;		// sector = 4KB, MUST align PageInSize

	block_size = ((allreadlen/0x1000)+1)*0x1000;
	// SW Protection: Start address
	SendReg(FISPROSTR, addr_index);
//	data32[3] = ReadReg(FISPROSTR);

	// SW Protection: End address
	SendReg(FISPROEND, addr_index+block_size);
//	data32[4] = ReadReg(FISPROEND);

	while (allreadlen)
	{
		ProcessBar(addr_index);

		if (allreadlen < rdseg) rdseg = allreadlen;

		for (i=0; i<rdseg; i+=8)
		{
			// SW Protection: Start address
//			SendReg(FISPROSTR, addr32);
		//	data32[3] = ReadReg(FISPROSTR);

			// SW Protection: End address
//			SendReg(FISPROEND, addr_index+rdseg);
		//	data32[4] = ReadReg(FISPROEND);

			SendReg(FIPEADR, addr_index+i);
		//	data32[4] = ReadReg(FIPEADR);

			// Lower 4-bytes data
			Wait_DFifo();
			data32.Words.Word0 = REG_DFIFO_DATA;
			Wait_DFifo();
			data32.Words.Word1 = REG_DFIFO_DATA;
			SendReg(FIWDATA0, data32.All);
//			g_databuf[0] = ReadReg(FIWDATA0);

			// Upper 4-bytes data
			Wait_DFifo();
			data32.Words.Word0 = REG_DFIFO_DATA;
			Wait_DFifo();
			data32.Words.Word1 = REG_DFIFO_DATA;
			SendReg(FIWDATA1, data32.All);
//			g_databuf[1] = ReadReg(FIWDATA1);

			// Program mode + Run
			SendReg(FIFWCNT, 0x1);
			for (j=0; j<timeout; j++)
			{
				bz_stat = ReadReg(FIFMON);
				if (j >= 0)
				{
					if (!(bz_stat & WBUSY_MASK)) break;
				}
			}
			if (j >= timeout)
			{
				res = FUNC_FAIL;
				ReleaseDfifo(allreadlen-(i+8));
//				g_databuf[4] = 0x3333;
				break;
			}
		}
		allreadlen -= rdseg;
		addr_index += rdseg;
	}
	// g_databuf[5] = addr_index;
	// 0x29[!4B] Erase/Program Disable
	SendReg(FIFEWEN, 0x2900);
//	g_databuf[5] = ReadReg(FIFEWEN);

	return res;
}

u32 EraseFlash(void)
{
	static u32 i, bz_stat, res;
	static u32 rdseg;
	static u32 addr_index;
	static u32 allreadlen;
	u32 timeout = 1000;

	res = FUNC_PASS;

	Get_OpPara();
	allreadlen = g_uiLength;
	addr_index = g_uiStartAddress;
	rdseg = 0x1000;		// sector = 4KB

	// Erase/ Program Enable
	SendReg(FIFEWEN, 0x294B);
//	g_databuf[0] = ReadReg(FIFEWEN);

	while (allreadlen)
	{
		ProcessBar(addr_index);

		if (allreadlen < rdseg) rdseg = allreadlen;

		// SW protection: Start Address
		SendReg(FISPROSTR, addr_index);
//		g_databuf[1] = ReadReg(FISPROSTR);

		// SW protection: End Address
		SendReg(FISPROEND, addr_index+rdseg);
//		g_databuf[2] = ReadReg(FISPROEND);

		// Block Start Address
		SendReg(FIPEADR, addr_index);
//		g_databuf[3] = ReadReg(FIPEADR);

		// Erase mode + Run
		SendReg(FIFWCNT, 0x3);
//		g_databuf[4] = ReadReg(FIFWCNT);

		for (i=0; i<timeout; i++)
		{
			bz_stat = ReadReg(FIFMON);
			if (i > 2)
			{
				if (!(bz_stat & WBUSY_MASK)) break;
			}
			Delayus(1);
		}
		if (i >= timeout)
		{
			res = FUNC_FAIL;
			break;
		}
		allreadlen -= rdseg;
		addr_index += rdseg;
	}

//	g_databuf[5] = addr_index;
	SendReg(FIFEWEN, 0x2900);
//	g_databuf[6] = ReadReg(FIFEWEN);
	return res;
}

u32 EraseOp(void)
{
	u32 res;

	res = EraseFlash();
//	res = blank_op();

	return res;
}

u32 unlock_op()
{
	u32 res;

	getKeycode();
	res = Chk_AM32_Ready();

	return res;
}


void getKeycode(void)
{
	u32 i;
	uDWORD Data32;

	ClearFifo();
	// Set dFIFO
	REG_CMP_CONTROL = 0x422;

	for (i=0; i<KEYCODE_SIZE; i++)
	{
		Wait_DFifo();
		Data32.Words.Word0 = REG_DFIFO_DATA;
		Wait_DFifo();
		Data32.Words.Word1 = REG_DFIFO_DATA;
		g_Keycode[i] = Data32.All;
	}
}

// End of file













