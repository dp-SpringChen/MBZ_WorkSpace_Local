
#include "dbg.h"
#include "MicroBlazeCore.h"
#include "ic_function.h"
#include "Dedi_para.h"
#include "sp_def.h"
//#include "jtag.h"
#include "jtag_op.h"

IC_INFO mbz_ic_info;

extern unsigned short sram[16];

#define MAX(a,b)    (((a) > (b)) ? (a) : (b))
#define MIN(a,b)    (((a) < (b)) ? (a) : (b))

#ifdef DNA
u32 Read_DNA(void)
{
	u32 Data[20];
	u32 DR_Data[2];
	u32 i=0, j;

	JTAG_GoTLReset();

	Data[i++] = XC3S_Command(IDCODE);

	DR_Data[0] = XC3S_ReadDR(32);

//	JTAG_Exit2RTI();
	JTAG_GoTLReset();

	Data[i++] = XC3S_Command(ISC_ENABLE);

	JTAG_ToShift(SHIFT_DR);
	MyJTAG_Shift(MSB, 1, 6, 0);
	Data[i++] = REG_BUSLAYER_BSR1;

	JTAG_RTI_DelayClk(12);

	Data[i++] = XC3S_Command(ISC_PROGRAM);

	for (j=0; j<6; j++)
	{
		if ((Data[i++] = XC3S_Command(CFG_IN)) == 0x19) break;
		Delayus(50);
	}
	Data[i++] = XC3S_Command(ISC_ENABLE);
	Data[i++] = XC3S_Command(ISC_DNA);

	Data[i++] = XC3S_ReadDR(32, 0);			// 57-bit DNA
	Data[i++] = XC3S_ReadDR(25, 1);

	Data[i++] = XC3S_Command(JSTART);
	Data[i++] = XC3S_Command(BYPASS);
	Data[i++] = XC3S_Command(ISC_DISABLE);
	Data[i++] = XC3S_Command(BYPASS);
	Data[i++] = XC3S_Command(BYPASS);

	JTAG_GoTLReset();

	return DR_Data[0];
}
#endif

u32 Get_FlushCheckSum()
{
	PSW_PARA para = (const PSW_PARA)&sram[0];
	u32 SizeInByte, i;
	u16 u16Data;

	SizeInByte = para->uiLength;
	for (i=0; i<SizeInByte; i+=2)
	{
		Wait_DFifo();
		u16Data = REG_DFIFO_DATA;
	}
}

u16 Spi_SendPtnLen(u16 Len)
{
	MyJTAG_ShiftDR(MSB, 0, 16, Len);
	return REG_BUSLAYER_BSR1;
}

u32 Spi_SendMagic(void)
{
	MyJTAG_ShiftDR(MSB, 0, 32, ISF_MAGIC_CODE);
	return REG_BUSLAYER_BSR1;
}

// return u32Data.Bytes.Byte2=StatusReg1, Byte1=StatusReg2
u32 Spi_GetStatusReg(void)
{
	uDWORD u32Data;

	JTAG_ToRTI();
	XC3S_Command(USER1);

	u32Data.All = Spi_SendMagic();

	Spi_SendPtnLen(3*8);
	MyJTAG_ShiftDR(MSB, LASTBIT, 24, 0xD70000);

	return (u32Data.All);
}

u32 Spi_GetJedecInfo(void)
{
	uDWORD u32Data;
	uWORD u16Data;

	JTAG_ToRTI();
	XC3S_Command(USER1);

	u32Data.All = Spi_SendMagic() << 8;
	u16Data.All = Spi_SendPtnLen(5*8);
	u32Data.Bytes.Byte0 = u16Data.Bytes.Byte1;

	MyJTAG_ShiftDR(MSB, 0, 8, 0x9F);
	MyJTAG_ShiftDR(MSB, LASTBIT, 32, 0);

	return u32Data.All;
}

u32 Polling_BusyBit(u32 Timeout)
{
	uDWORD u32Data;
	u32 i, Timeoutx4= Timeout*4;


	Spi_GetStatusReg();  // The first is dummy, is not an available value.
	for (i=0; i<Timeoutx4; i++)
	{
		u32Data.All = Spi_GetStatusReg();
		if ((u32Data.Bytes.Byte2 & 0xC0) == 0x80) break; // Also check COMPARE bit[6] is necessary
		Delayus(250);
	}
	if (i == Timeoutx4) return g_FAIL;

	JTAG_GoTLReset();
	return g_SUCCESS;
}

u16 SwapByte(u16 uData)
{
	uWORD TempData, RetData;

	TempData.All = uData;
	RetData.Bytes.Byte0 = TempData.Bytes.Byte1;
	RetData.Bytes.Byte1 = TempData.Bytes.Byte0;

	return RetData.All;
}

void Spi_GetData2Fifo(u16 uData, u32 Swap)
{
	Wait_UFifo();
	if (Swap) REG_UFIFO_DATA = SwapByte(uData);
	else REG_UFIFO_DATA = uData;
}


void Spi_GetRegisters(u8 Reg1ByteComnmand)
{
	u32 i, count, EndBit=0, SizeInByte;
	PSW_PARA para = (const PSW_PARA)&sram[0];  // para reflesh by each command

	SizeInByte = para->uiLength;
	JTAG_GoTLReset();

	XC3S_Command(USER1);
	Spi_SendMagic();
	Spi_SendPtnLen((SizeInByte+4)*8);		// 4-bytes command

	MyJTAG_ShiftDR(MSB, 0, 8, Reg1ByteComnmand);
	MyJTAG_ShiftDR(MSB, 0, 24, 0);
	count = SizeInByte/4;
	for (i=0; i<count; i++)
	{
		if (i==(count-1)) EndBit = LASTBIT;
		MyJTAG_ShiftDR(MSB, EndBit, 32, 0);
	}
	XC3S_Command(USER1);

	EndBit = 0;
	MyJTAG_ShiftDR(MSB, 0, 32, 0);

	count = SizeInByte/2;
	for (i=0; i<count; i++)
	{
		if (i==(count-1)) EndBit = LASTBIT;
		MyJTAG_ShiftDR(MSB, EndBit, 16, 0);
		Spi_GetData2Fifo(REG_BUSLAYER_BSR1, 1);
	}

	JTAG_GoTLReset();
}

// CommandOnly = 1 or 0
u32 Spi_4ByteCommand(u32 FourByteComnmand, u32 CommandOnly)
{
	u32 i, count, EndBit=0, SizeInByte;
	PSW_PARA para = (const PSW_PARA)&sram[0];  // para reflesh by each command

	if (CommandOnly)
	{
		SizeInByte = 4;
		EndBit = LASTBIT;
	}
	else SizeInByte = para->uiLength;
	JTAG_GoTLReset();

	XC3S_Command(USER1);
	Spi_SendMagic();
	Spi_SendPtnLen((SizeInByte+4)*8);		// 4-bytes command

	MyJTAG_ShiftDR(MSB, EndBit, 32, FourByteComnmand);

	if (!CommandOnly)
	{
		count = SizeInByte/2;
		for (i=0; i<count; i++)
		{
			if (i==(count-1)) EndBit = LASTBIT;
			Wait_DFifo();
			MyJTAG_ShiftDR(MSB, EndBit, 16, SwapByte(REG_DFIFO_DATA));
		}
	}
	JTAG_GoTLReset();
	if (Polling_BusyBit(50)==g_FAIL) return g_FAIL;
	JTAG_GoTLReset();
	return g_SUCCESS;
}


u32 Get_FlashData(u32 PgCnt, u32 PgIndex, u32 PgSz, u32 LAddr, u32 Len)
{
	uDWORD u32Data, u32BSR1;
	uWORD Page;
	u32 Length, cmd, i, count, EndBit=0;
	u16 u16Data;

	Length = (Len+4)*8;

	// ug333.pg55, .pg95
	Page.All = PgIndex << gPageAddr; 	// 512/528-byte per Page, Shift 1 bit
	if (!gPowerOf2_Mode) Page.All = Page.All << 1;	// 264/528 PageSize, Shift 1 bit

	u32Data.Bytes.Byte3 = 0x03;
	u32Data.Bytes.Byte2 = Page.Bytes.Byte1;
	u32Data.Bytes.Byte1 = Page.Bytes.Byte0 | ((LAddr>>8)& 0x1);
	u32Data.Bytes.Byte0 = LAddr & 0xff;

	cmd = ReadSram(VOFS_COMMAND);

	JTAG_GoTLReset();
	XC3S_Command(USER1);

	Spi_SendMagic();
	// Value start from 2nd Page, 5th byte
	u16Data = SwapByte(Spi_SendPtnLen(Length));

	if (PgCnt)
	{
		if(cmd == VCMD_READ)
		{
			Spi_GetData2Fifo(u16Data, 0);
		}
		if(cmd == VCMD_VERIFY)
		{
			Wait_DFifo();
			if (REG_DFIFO_DATA != u16Data) return g_FAIL;
		}
		if(cmd == VCMD_BLANK_CHECK)
		{
			if (u16Data != 0xFFFF) return g_FAIL;
		}
	}

	MyJTAG_ShiftDR(MSB, 0, 32, u32Data.All);
	u32BSR1.All = REG_BUSLAYER_BSR1;
	if (PgCnt)
	{
		if(cmd == VCMD_READ)
		{
			Spi_GetData2Fifo(u32BSR1.Words.Word1, 1);
			Spi_GetData2Fifo(u32BSR1.Words.Word0, 1);
		}
		if(cmd == VCMD_VERIFY)
		{
			Wait_DFifo();
			if (REG_DFIFO_DATA != SwapByte(u32BSR1.Words.Word1)) return g_FAIL;
			Wait_DFifo();
			if (REG_DFIFO_DATA != SwapByte(u32BSR1.Words.Word0)) return g_FAIL;
		}
		if(cmd == VCMD_BLANK_CHECK)
		{
			if (u32BSR1.All != 0xFFFFFFFF) return g_FAIL;
		}
	}

	count = Len/2;
	for (i=0, EndBit=0; i<count; i++)
	{
		if (i==(count-1)) EndBit = LASTBIT;
		MyJTAG_ShiftDR(MSB, EndBit, 16, 0);
		u16Data = SwapByte(REG_BUSLAYER_BSR1);
		if (PgCnt)
		{
			if (i<(count-3))		// Discard last 6-bytes
			{
				if(cmd == VCMD_READ)
				{
					Spi_GetData2Fifo(u16Data, 0);
				}
				if(cmd == VCMD_VERIFY)
				{
					Wait_DFifo();
					if (REG_DFIFO_DATA != u16Data) return g_FAIL;
				}
				if(cmd == VCMD_BLANK_CHECK)
				{
					if (u16Data != 0xFFFF) return g_FAIL;
				}
			}
		}
	}
	JTAG_GoTLReset();

	return g_SUCCESS;
}

u32 ReadOp(void)
{
	u32 RestLen;
	u32 AddrIndex;
	u32 DoingLen;
	u32 LoAddr;
	u32 PgCnt = 0;
	PSW_PARA para = (const PSW_PARA)&sram[0];  // para reflash by each command


	DoingLen = gDevPageSize;
	AddrIndex = para->uiStartAddress;
	RestLen = para->uiLength+gDevPageSize;	// Page-0 no data, but need

	LoAddr = AddrIndex - (AddrIndex/gDevPageSize)*gDevPageSize;

	u32 i;
	u16 u16Data;
//	for (i=0; i<para->uiLength; i+=2)
//	{
//		Wait_DFifo();
//		u16Data = REG_DFIFO_DATA;
//	}

//	return g_SUCCESS;

	JTAG_GoTLReset();
	while (RestLen)
	{
		DoingLen = MIN (RestLen, DoingLen);
		if (Get_FlashData (PgCnt++, AddrIndex/gDevPageSize, gDevPageSize, LoAddr, DoingLen)==g_FAIL)
			return g_FAIL;
		// Put return address for progress bar before calculation
		// Because Length+1 Page, Addr will more than 1 page size.
		WriteSram(VOFS_LAST_SUCCESS_L, AddrIndex&0xFFFF);
		WriteSram(VOFS_LAST_SUCCESS_H, AddrIndex>>16);

		RestLen -= DoingLen;
		AddrIndex += DoingLen;
	}
	return g_SUCCESS;
}

void Spi_ProgData(u32 Len)
{
	u32 i, EndBit, count;

	count = Len/2;
	for (i=0, EndBit=0; i<count; i++)
	{
		if (i==count-1) EndBit = LASTBIT;
		Wait_DFifo();
		MyJTAG_ShiftDR(MSB, EndBit, 16, SwapByte(REG_DFIFO_DATA));
	}
}

u32 Write_SecurityData()
{
	u32 Length;
	u32 OpCmd = SECURITY_PROGRAM4B;		// Security Register Program Command
	u32 UserSecurityLen = SECURITY_USER_LENGTH;	// 128-bytes, first 64-bytes for user. OTP

	Length = (UserSecurityLen+4)*8;

	JTAG_GoTLReset();
	XC3S_Command(USER1);

	Spi_SendMagic();
	Spi_SendPtnLen(Length);
	MyJTAG_ShiftDR(MSB, 0, 32, OpCmd);

	Spi_ProgData(UserSecurityLen);
	JTAG_GoTLReset();

	if (Polling_BusyBit(50)==g_FAIL) return g_FAIL;

	ReleaseDfifo(SECURITY_USER_LENGTH); 	// 2nd 64-byte, not for User
	return g_SUCCESS;
}

void Write_FlashData(u32 PgIndex, u32 PgSz, u32 Len)
{
	uWORD Page;
	uDWORD OpCmd;
	u32 Length;

	Length = (Len+4)*8;

	Page.All = PgIndex << gPageAddr;
	if (!gPowerOf2_Mode) Page.All = Page.All << 1;

	OpCmd.Bytes.Byte3 = PAGE_PROG_WITH_ERASE1B; //Page Program Through Buffer with Erase
	OpCmd.Bytes.Byte2 = Page.Bytes.Byte1;
	OpCmd.Bytes.Byte1 = Page.Bytes.Byte0;
	OpCmd.Bytes.Byte0 = 0;

	JTAG_GoTLReset();
	XC3S_Command(USER1);

	Spi_SendMagic();
	Spi_SendPtnLen(Length);
	MyJTAG_ShiftDR(MSB, 0, 32, OpCmd.All);

	Spi_ProgData(Len);

	JTAG_GoTLReset();
}

u32 ProgramOp(void)
{
	u32 RestLen;
	u32 AddrIndex;
	u32 DoingLen;
	PSW_PARA para = (const PSW_PARA)&sram[0];  // para reflash by each command

	DoingLen = gDevPageSize;
	AddrIndex = para->uiStartAddress;
	RestLen = para->uiLength;

	JTAG_GoTLReset();
	while (RestLen)
	{
		DoingLen = MIN (RestLen, DoingLen);

		Write_FlashData (AddrIndex/gDevPageSize, gDevPageSize, DoingLen);
		if (Polling_BusyBit(50)==g_FAIL) return g_FAIL;

		RestLen -= DoingLen;
		AddrIndex += DoingLen;

		WriteSram(VOFS_LAST_SUCCESS_L, AddrIndex&0xFFFF);
		WriteSram(VOFS_LAST_SUCCESS_H, AddrIndex>>16);
	}
	return g_SUCCESS;
}

u32 EraseOp(void)
{
	u32 i, AddrIndex;
	u32 PageNum;
	uWORD uAddr;
	uDWORD OpCmd;
//	u32 SECTOR_PROTECT_ERASE4B = 0x3D2A7FCF;

	PageNum = mbz_ic_info.uiEraseParameter;	// Page Number
//	PgSize = mbz_ic_info.uiPageSizeInByte;
	AddrIndex = 0;
 	JTAG_GoTLReset();

	// Erase Sector Protection
	// At power-up, the Sector Protection feature is disabled, 0x0.
	// Becasue Protection erase, the value will be 0xFF, as Protected.
//	if (Spi_4ByteCommand(SECTOR_PROTECT_ERASE4B, 1) == g_FAIL) return FUNC_FAIL;

	OpCmd.Bytes.Byte3 = PAGE_ERASE1B;		// 0x81: Page Erase
	OpCmd.Bytes.Byte0 = 0;
//	Spi_GetRegister(AT45_PROTECT_READ);
	for (i=0; i<PageNum; i++)
	{
		uAddr.All = i << gPageAddr;
		if (!gPowerOf2_Mode) uAddr.All = uAddr.All << 1;

		OpCmd.Bytes.Byte2 = uAddr.Bytes.Byte1;
		OpCmd.Bytes.Byte1 = uAddr.Bytes.Byte0;

		XC3S_Command(USER1);

		Spi_SendMagic();
		Spi_SendPtnLen(4*8);		// 4-bytes command
		MyJTAG_ShiftDR(MSB, LASTBIT, 32, OpCmd.All); // DisableProtectOp

		if (Polling_BusyBit(50)==g_FAIL) return g_FAIL;

		AddrIndex += (mbz_ic_info.uiBlockSizeByte);  // 8-Pages per Block
		WriteSram(VOFS_LAST_SUCCESS_L, AddrIndex&0xFFFF);
		WriteSram(VOFS_LAST_SUCCESS_H, AddrIndex>>16);
	}
	JTAG_GoTLReset();
	return g_SUCCESS;
}

void Xilinx_WriteSPI_ACCESS()
{
	u32 i, EndBit=0;
	uWORD uData, uDR_Data;
	u32 Cfg_Len;
	PSW_PARA para = (const PSW_PARA)&sram[0];  // para reflash by each command

	ClearFifo();
	REG_CMP_CONTROL = 0x422;

	Cfg_Len = para->uiLength;

	JTAG_GoTLReset();
	flow_enable();

	XC3S_Command(JPROGRAM);
	for (i=0; i<10; i++)
	{
		if (XC3S_Command(CFG_IN) == 0x19) break;	// wait for INIT=1
		Delayus(50);
	}

	XC3S_Command(ISC_ENABLE);
	XC3S_Command(ISC_DNA);

	XC3S_ReadDR(MSB, 32, 0);			// 57-bit DNA
	XC3S_ReadDR(MSB, 32, LASTBIT);
	JTAG_RTI_DelayClk(1);

	// Program Legacy
	XC3S_Command(JSHUTDOWN);
	JTAG_RTI_DelayClk(SC3SAN_TCKLEN);
	XC3S_Command(CFG_IN);

	for (i=0; i<Cfg_Len; i+=2)
	{
		Wait_DFifo();
		uData.All = REG_DFIFO_DATA;
		uDR_Data.Bytes.Byte0 = uData.Bytes.Byte1;
		uDR_Data.Bytes.Byte1 = uData.Bytes.Byte0;
		if (i== (Cfg_Len-2)) EndBit = LASTBIT;
		MyJTAG_ShiftDR(MSB, EndBit, 16, uDR_Data.All);
	}

	JTAG_RTI_DelayClk(1);
	XC3S_Command(JSTART);
	JTAG_RTI_DelayClk(SC3SAN_TCKLEN*2);
	XC3S_Command(BYPASS);
	MyJTAG_ShiftDR(MSB, LASTBIT, 1, 0);
	JTAG_RTI_DelayClk(1);

	flow_disable();

	JTAG_GoTLReset();
}


// End of File
