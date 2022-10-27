
#include "dbg.h"
#include "MicroBlazeCore.h"
#include "ic_function.h"
#include "Dedi_para.h"
#include "I2C.h"
#include "sp_def.h"
#include "raa215300.h"

IC_INFO mbz_ic_info;
uDWORD opStartAddress, opLength;

#define IIC_REG_ADDR(x)		IIC_SendData(x)

#define MAX(a,b)    (((a) > (b)) ? (a) : (b))
#define MIN(a,b)    (((a) < (b)) ? (a) : (b))

#define SLAVE_WR(addr)		((addr<<1) & 0xfe)
#define SLAVE_RD(addr)		((addr<<1) | 0x1)

#define VPROG_21V		2		// IO3

// dummy bits: cnt: 1~32
void DummyBits(u8 cnt)
{
	u32 ret;

	REG_BUSLAYER_BSW0 = 0x06000043;
	REG_BUSLAYER_BSW1 = cnt;
	REG_BUSLAYER_BSW2 = 0xffffffff;
	REG_BUSLAYER_RUN;
	do
	{
		ret = REG_BUSLAYER_BSR0;
	} while (!(ret & 1));
}

void VprogEnable (void)
{
	REG_GPIO_IN_OUT_CONFIG = 0x0F10;	// Assign IO3 as PP Output
	Delayus(100);

	SET_PORT(VPROG_21V);
	Delayms(200); 			// At least 160ms, 21V will stable @ no load
}

void VprogDisable(void)
{
	CLEAR_PORT(VPROG_21V);	// At least 3.5s, 21V will be discharge to 0V.
							// Add discharge resistor 100k, Discharge time 1.5s
	Delayms(1500); 			// For 21V Discharge time
}

void WriteReg(u32 SlaveAddr, u32 RegAddr, u32 Data32)
{
	IIC_Start();
	IIC_Slave_Addr(SLAVE_WR(SlaveAddr));
	IIC_Check_ACK(500);

	IIC_REG_ADDR(RegAddr);
	IIC_Check_ACK(500);

	IIC_SendData(Data32);
	IIC_Check_ACK(500);
	IIC_Stop();
}

u32 ReadReg(u32 SlaveAddr, u32 RegAddr, u32 count)
{
	u32 i, Value32;

	IIC_Start();
	IIC_Slave_Addr(SLAVE_WR(SlaveAddr));
	IIC_Check_ACK(500);

	IIC_REG_ADDR(RegAddr);
	IIC_Check_ACK(500);
	IIC_Stop();
	Delayus(50);

	IIC_Start();
	IIC_Slave_Addr(SLAVE_RD(SlaveAddr));
	IIC_Check_ACK(500);

	for (i=0; i<count;)
	{
		Value32 = IIC_ReadData();
		i++;
		if (i == count) IIC_NACK();
		else IIC_ACK();
	}
	IIC_Stop();

	return Value32;
}

u32 Get_IIC_SlaveAddr(void)
{
	u32 Slave_Index, ACK_Status, Slave_Val;

	for (Slave_Index=1; Slave_Index<0x80; Slave_Index++)
	{
		IIC_Start();
		IIC_Slave_Addr(SLAVE_WR(Slave_Index));
		ACK_Status = IIC_Check_ACK(500);
		IIC_Stop();
		Delayus(50);
        if (ACK_Status == g_ACK)
        {
        	// Check Slave Address if same as internal value.
        	Slave_Val = ReadReg(Slave_Index, MAIN_SLAVE_ADDR_REG, 1);
        	// value = 0 or 0x12, Slave address = 0x12
        	if (Slave_Index == 0x12)
        	{
        		if (Slave_Val == 0 || Slave_Val == 0x12)
        			break;
        	}
        	if (Slave_Val == Slave_Index)
        		break;
        }
	}
	Delayus(100);

	if (Slave_Index == 0x80) return g_FAIL;

	// Read Register[0x6E], default value is 0xA8.
	// Check if the chip is place correct
	if (ReadReg(Slave_Index, 0x6E, 1) != 0xA8) return g_FAIL;

	MAIN_SLAVE_ADDR = Slave_Index;

	return g_SUCCESS;
}

u32 InitOp(void)
{
	u32 res;

	GPIO_Initialize();
	I2C_GPIO_send_setting();
	SET_BAUDRATE(BR_400000HZ);	// Speed = 400KHz
	DummyBits(0);

	res = Get_IIC_SlaveAddr();	// Scan active I2C Device Slave address

	return res;
}

u32 ReadIdOp(u8 *pData8)
{
	// Only Chip ID.
	// Discard Reversion, not a fixed value.
	pData8[0] = ReadReg(MAIN_SLAVE_ADDR, CHIP_ID, 1);

	return g_SUCCESS;
}

// This ReadOp() for debug. Enable by DisableOpration[4]
// EEPROM Type: Disable by config_file.xml.DisableOpration[4]
u32 ReadOp(void)
{
	u32 i;
	u32 RestLen;
	u32 AddrIndex;
	u32 DoingLen;
	uWORD u16Data;
	u32 SlaveAddr;


	get_opStartAddress();
	get_opLength();

	DoingLen = 0x100; // Register 0x100 size
	AddrIndex = opStartAddress.All;
	RestLen = opLength.All;

	ClearFifo();
	// Set uFIFO
	REG_CMP_CONTROL = 0x0010; // UFIFO FULL,

	while (RestLen)
	{
		DoingLen = MIN (RestLen, DoingLen);
		for (i=0; i<DoingLen; )
		{
			if (i<=0x13) SlaveAddr = RTC_SLAVE_ADDR;
			else SlaveAddr = MAIN_SLAVE_ADDR;
			g_RegBuf[i] = ReadReg(SlaveAddr, i, 1);
			u16Data.Bytes.Byte0 = g_RegBuf[i++];
			g_RegBuf[i] = ReadReg(SlaveAddr, i, 1);
			u16Data.Bytes.Byte1 = g_RegBuf[i++];
			Wait_UFifo();
			REG_UFIFO_DATA = u16Data.All;
		}
		RestLen -= DoingLen;
		AddrIndex += DoingLen;
	}
	return g_SUCCESS;
}

u32 ProgramOp(void)
{
	u32 i, j, New_MainSlaveAddr;
	u32 RestLen;
	u32 AddrIndex;
	u32 DoingLen;
	uWORD Data16;
	u32 Timeout = 500;

	Init_RegType();

	get_opStartAddress();
	get_opLength();

	DoingLen = 0x100; // 0x100
	AddrIndex = opStartAddress.All;
	RestLen = opLength.All;

	ClearFifo();
	// Set dFIFO
	REG_CMP_CONTROL = 0x422;

	while (RestLen)
	{
		DoingLen = MIN (RestLen, DoingLen);

		for (i=0, j=0; i<DoingLen/2; i++)
		{
			Wait_DFifo();
			Data16.All = REG_DFIFO_DATA;
			g_RegBuf[j++] = Data16.Bytes.Byte0;
			g_RegBuf[j++] = Data16.Bytes.Byte1;
		}

		New_MainSlaveAddr = g_RegBuf[MAIN_SLAVE_ADDR_REG];
		if (New_MainSlaveAddr == 0) New_MainSlaveAddr = DEF_MAIN_SLAVE_ADDR;

		WriteReg(MAIN_SLAVE_ADDR, MAIN_SLAVE_ADDR_REG, New_MainSlaveAddr);
		MAIN_SLAVE_ADDR = New_MainSlaveAddr;
		for (i=0; i<DoingLen; i++)
		{
			switch (g_RegType[i])
			{
			case R_W_E_TYPE:
				WriteReg(MAIN_SLAVE_ADDR, i, g_RegBuf[i]);
				break;
			case R_W_TYPE:
			case R_TYPE:
			case NON_USED_TYPE:
				break;
			}
		}

		// Vprog after register data ready.
		VprogEnable ();
		// Start of Write
		WriteReg(MAIN_SLAVE_ADDR, EEPROM_CONTROL, WRITE_START);
		Delayms(500);		// tEE_WRITE ~300ms

		for (i=0; i<Timeout ; i++)
		{
			if ((ReadReg(MAIN_SLAVE_ADDR, FAULT_LATCHED_STATUS6, 1) & BIT4_NVM_ERROR_LATCHED) == 0)
				break;
			Delayms(1);
		}

		// End of Write
		WriteReg(MAIN_SLAVE_ADDR, EEPROM_CONTROL, WRITE_END);

		VprogDisable ();	// Include Discharge time.

		if (i ==Timeout) return g_FAIL;

		RestLen -= DoingLen;
		AddrIndex += DoingLen;
	}

	return g_SUCCESS;
}

u32 VerifyOp(void)
{
	u32 i, j, Ver_MainSlaveAddr;
	u32 RestLen;
	u32 AddrIndex;
	u32 DoingLen;
	uWORD Data16;
	u32 SlaveAddr;

	Init_RegType();

	get_opStartAddress();
	get_opLength();

	DoingLen = 0x100; // Register 0x100 size
	AddrIndex = opStartAddress.All;
	RestLen = opLength.All;

	ClearFifo();
	// Set dFIFO
	REG_CMP_CONTROL = 0x422;  // DFIFO

	// Re-load EEPROM to Registers.
	// Need delay a couple of time. At least 3ms.
//	WriteReg(MAIN_SLAVE_ADDR, 0xff, 1);
//	Delayms(5);
	while (RestLen)
	{
		DoingLen = MIN (RestLen, DoingLen);
		for (i=0, j=0; i<DoingLen/2; i++)
		{
			Wait_DFifo();
			Data16.All = REG_DFIFO_DATA;
			g_RegBuf[j++] = Data16.Bytes.Byte0;
			g_RegBuf[j++] = Data16.Bytes.Byte1;
		}
		Ver_MainSlaveAddr = g_RegBuf[MAIN_SLAVE_ADDR_REG];
		if (Ver_MainSlaveAddr == 0) Ver_MainSlaveAddr = DEF_MAIN_SLAVE_ADDR;
		MAIN_SLAVE_ADDR = Ver_MainSlaveAddr;
		for (i=0; i<DoingLen; i++)
		{
			if (i<=0x13) SlaveAddr = RTC_SLAVE_ADDR;
			else SlaveAddr = MAIN_SLAVE_ADDR;
			switch (g_RegType[i])
			{
			case R_W_E_TYPE:
				//data = ReadReg(SlaveAddr, i, 1);
				if ((ReadReg(SlaveAddr, i, 1)&0xff) != g_RegBuf[i])
					return g_FAIL;
				break;
			case R_W_TYPE:
			case R_TYPE:
			case NON_USED_TYPE:
				break;
			}
		}
		RestLen -= DoingLen;
		AddrIndex += DoingLen;
	}
	return g_SUCCESS;
}

// EEPROM Type: Disable by config_file.xml.DisableOpration[1]
u32 BlankOp(void)
{

	return g_SUCCESS;
}

// EEPROM Type: Disable by config_file.xml.DisableOpration[0]
u32 EraseOp(void)
{

	return g_SUCCESS;
}

void get_opStartAddress(void)
{
	opStartAddress.Words.Word1 = ReadSram(VOFS_START_ADDR_H);
	opStartAddress.Words.Word0 = ReadSram(VOFS_START_ADDR_L);
}

void get_opLength(void)
{
	opLength.Words.Word1 = ReadSram(VOFS_LENGTH_H);
	opLength.Words.Word0 = ReadSram(VOFS_LENGTH_L);
}


// End of File
