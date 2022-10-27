/*
 * bdm.c
 *
 *  Created on: 2022¦~8¤ë9¤é
 *      Author: Spring.Chen
 */

#include "bdm.h"
#include "sp_def.h"


void BDM_GPIO_Initial(void)
{
	//IO function config: 00:GPIO 1x:Buslayer defined
	//	IO8		IO7		IO6		IO5		IO4		IO3		IO2		IO1
	//	10		00		10		00		00		00		00		00
	//			RST		BKGD
	REG_GPIO_FUNCTION_CONFIG = 0x8800; // 0x0800;
	//IO inout config: 00:input(HZ) 01:push pull 10:open drain 11:Buslayer defined
	//	IO8		IO7		IO6		IO5		IO4		IO3		IO2		IO1
	//	11		10		11		00		00		01		00		00
	//			OD		OD						PP
	REG_GPIO_IN_OUT_CONFIG = 0xec10; // 0x2C10;

	//IO8:01 IO7:00 IO6:10 IO5:00 IO4:00 IO3:00 IO2:00 IO1:00
	//Bit[15:12]:00 Bit[11]:0(MSB) Bit[10]:0(SD1 open drain) Bit[9]:0(SD0 open drain) Bit[8]:0(SCK PP)
	//Bit[7:4]:5(IO6) Bit[3:2]:00(T0) Bit[1:0]:00(LLHH)
	REG_BUSLAYER_BSW0 = BSW0_BDM_OUTCFG;		// Output; Input: REG_BUSLAYER_BSW0 = 0x00000057
}

void Buslayer_BKGD_HiBit(void)
{
	u32 ret;

//	REG_BUSLAYER_BSW0 = BSW0_BDM_OUTCFG;
	REG_BUSLAYER_BSW1 = 16;
	REG_BUSLAYER_BSW2 = 0x0FFF;
	REG_BUSLAYER_RUN;
	do
	{
		ret = REG_BUSLAYER_BSR0;
	}
	while(!(ret&1));
}

void Buslayer_BKGD_LoBit(void)
{
	u32 ret;

//	REG_BUSLAYER_BSW0 = BSW0_BDM_OUTCFG;
	REG_BUSLAYER_BSW1 = 16;
	REG_BUSLAYER_BSW2 = 0x0007;
	REG_BUSLAYER_RUN;
	do
	{
		ret = REG_BUSLAYER_BSR0;
	}
	while(!(ret&1));
}

void Buslayer_BKGD_Send(u32 count, u32 value)
{
	u32 ret;

//	REG_BUSLAYER_BSW0 = BSW0_BDM_OUTCFG;
	REG_BUSLAYER_BSW1 = count;
	REG_BUSLAYER_BSW2 = value;
	REG_BUSLAYER_RUN;
	do
	{
		ret = REG_BUSLAYER_BSR0;
	}
	while(!(ret&1));
}

void SendByte(u8 ByteData)
{
	int i;

	for (i=0; i<8; i++)
	{
		if (ByteData & gMSBBitMask[i])
			Buslayer_BKGD_HiBit();
		else
			Buslayer_BKGD_LoBit();
	}
}

void BDM_Sync(void)
{
	u32 i, j, SYNC_Time=0x10;

	REG_BUSLAYER_BSW0 = BSW0_BDM_OUTCFG;

	for (i=0; i<1; i++) Buslayer_BKGD_Send(1, 0xffffffff);
	Delayus(100);
	for (i=0; i<1; i++) Buslayer_BKGD_Send(1, 0);
	Delayms(1);

	REG_BUSLAYER_BSW0 = BSW0_BDM_INCFG;

	i=2000;
	while (i)
	{
		if (!(REG_GPIO_READ & BDM_BKGD_IO))
		{
			REG_MISC_TIMER = 0xffff;
			break;
		}
//		Delayus(1);  // Conflict with REG_MISC_TIMER
		i--;
	}
	if (i)
	{
		j=2000;
		while (j)
		{
			if ((REG_GPIO_READ & BDM_BKGD_IO))
			{
				SYNC_Time = REG_MISC_TIMER;
				break;
			}
//			Delayus(1);
			j--;
		}
	}

	g_BusTime = ((0xffff-SYNC_Time)/128)/4;
	SET_BAUDRATE(g_BusTime|0x10000);

	Buslayer_BKGD_Send(1, 0xffffffff);
	Delayus(200);
	REG_BUSLAYER_BSW0 = BSW0_BDM_OUTCFG;
	Buslayer_BKGD_Send(1, 0xffffffff);

	SendByte(0xD5);

//	Buslayer_BKGD_Send(3, 0xf);
	REG_BUSLAYER_BSW0 = BSW0_BDM_INCFG;
//	Buslayer_BKGD_Send(16, 0);

	for (i=0; i<3; i++) Buslayer_BKGD_Send(16, 1);
	Buslayer_BKGD_Send(5, 1);
}

void ReadReg(u8 op, u16 Addr)
{
	uWORD uAddr, Data;
	u32 i, j;
	u16 R_BitData, ByteData[2]={0};

	uAddr.All = Addr;

	BDM_Sync();

	REG_BUSLAYER_BSW0 = BSW0_BDM_OUTCFG;
	SendByte(op);
	SendByte(uAddr.Bytes.Byte1);
	SendByte(uAddr.Bytes.Byte0);
//	Buslayer_BKGD_Send(2, 0x0);
	REG_BUSLAYER_BSW0 = BSW0_BDM_INCFG;

	i=200;
	while (i)
	{
		if (!(REG_GPIO_READ & BDM_BKGD_IO)) break;
		Delayus(1);
		i--;
	}
	if (i)
	{
		j=200;
		while (j)
		{
			if ((REG_GPIO_READ & BDM_BKGD_IO)) break;
			Delayus(1);
			j--;
		}
	}
	Buslayer_BKGD_Send(3, 1);

	for (i=0; i<2; i++)
	{
		for (j=0; j<8; j++)
		{
			REG_BUSLAYER_BSW0 = BSW0_BDM_OUTCFG;
			Buslayer_BKGD_Send(3, 0);		// 3~4 bus clock output
			REG_BUSLAYER_BSW0 = BSW0_BDM_INCFG;
			Buslayer_BKGD_Send(13, 1);		// Till 1-TC complete
			R_BitData = REG_BUSLAYER_BSR1;	// MSB, Get R_Data[6], 9th BC.
			if (R_BitData & 0x80) ByteData[i] |= gMSBBitMask[j];
		}
	}
	Data.Bytes.Byte1 = ByteData[0];
	Data.Bytes.Byte0 = ByteData[1];
}

void WriteReg(u8 op, u16 Addr, u16 Data)
{
	uWORD uAddr, uData;
	u32 i, j;

	uAddr.All = Addr;
	uData.All = Data;
	BDM_Sync();

	REG_BUSLAYER_BSW0 = BSW0_BDM_OUTCFG;
	SendByte(op);
	SendByte(uAddr.Bytes.Byte1);
	SendByte(uAddr.Bytes.Byte0);
	SendByte(uData.Bytes.Byte1);
	SendByte(uData.Bytes.Byte0);

	REG_BUSLAYER_BSW0 = BSW0_BDM_INCFG;

	j=200;
	while (j)
	{
		if (!(REG_GPIO_READ & BDM_BKGD_IO)) break;
		Delayus(1);
		j--;
	}

	Buslayer_BKGD_Send(16, 1);  // 1-TC ACK
	for (i=0; i<15; i++) Buslayer_BKGD_Send(10, 1); // 150-BC, Before Next Command
}

void BDM_Test(void)
{
	BDM_GPIO_Initial();
	PowerSetting(VPP_HV_ON);
	Delayms(1500);

	Buslayer_BKGD_Send(1, 0);

	BDM_RST_LO;
	Delayus(500);
	BDM_RST_HI;
	Delayus(500);


	ReadReg(0xE4, 0xFF01);

	WriteReg(0xC4, 0xFF01, 0x00C4);

	ReadReg(0xE4, 0xFF01);

	ReadReg(0xE8, 0x001A);

	Delayms(2);
	BDM_RST_LO;

	PowerSetting(VPP_HV_OFF);
	BDM_GPIO_Initial();
}
// end of File
