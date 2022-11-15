#include "SWD.h"

#include "dbg.h"
#include "MicroBlazeCore.h"
#include "ic_function.h"
#include "Dedi_para.h"

IC_INFO info;

//v100	Raphael	create file
//v101	Raphael	add SWD_RData_FIFO()
//v102	Raphael	simplify the source code

//#define BSW0_RD	0x40000930	// 0x40000930
//#define BSW0_WR 0x40800B30
#define BSW0_RD	0x40000930	// 0x40000930
#define BSW0_WR 0x40800B30


void MySWD_IO_control(void)
{
	//REG_BUSLAYER_BSW0 = 0x40C80758;
//	IO function config: 00:GPIO 1x:Buslayer defined
//	IO8		IO7		IO6		IO5		IO4		IO3		IO2		IO1
//	10 		00  	00		00		10		00		10		00
//	SWCLK					nRST	SWDIO
	REG_GPIO_FUNCTION_CONFIG = 0x8080; //set which pin for buslayer or GPIO
//	IO inout config: 00:input(HZ) 01:push pull 10:open drain 11:Buslayer defined
//	IO8		IO7		IO6		IO5		IO4		IO3		IO2		IO1
//	11		00		00		01		11		00		00		00
//	SWCLK					nRST	SWDIO
	REG_GPIO_IN_OUT_CONFIG = 0xC1C0;
}

void MyJTAGToSWD(void)
{
	//SWD_IO_control();
	MyBusLayer_Output(60, 0xFFFFFFFF);
	MyBusLayer_Output(16, 0xE79E);
	MyBusLayer_Output(60, 0xFFFFFFFF);
	MyBusLayer_Output(16, 0xEDB6);
	MyBusLayer_Output(60, 0xFFFFFFFF);
	MyBusLayer_Output(16, 0x0);
}

void MySWD_CMD(unsigned int cmd)
{
	MyBusLayer_Output(8, cmd);
}

unsigned int MySWD_ACK(void)
{
	unsigned int ret = 0, ACK;

	//SWD_IO_control();

	//IO8:01 IO7:00 IO6:00 IO5:00 IO4:10 IO3:00 IO2:00 IO1:00
	//Bit[15:12]:0000 Bit[11]:1(LSB) Bit[10]:0(SD1 open drain) Bit[9]:0(SD0 open drain) Bit[8]:1(SCK push/pull)
	//Bit[7:4]:3(IO4) Bit[3:2]:00(T0) Bit[1:0]:00(LLHH)
	MyTrn_Bit();

	REG_BUSLAYER_BSW0 = BSW0_RD;
	Delayus(10);
	REG_BUSLAYER_BSW1 = 3;		//ACK
	REG_BUSLAYER_RUN;
	do
	{
		ret = REG_BUSLAYER_BSR0;
	}
	while (!(ret&1));

//	ACK = REG_BUSLAYER_BSR1;
//	ACK = ACK & 0x7;
	return REG_BUSLAYER_BSR1;
}

unsigned int MySWD_RData(void)
{
	unsigned int ret = 0, R_Dara;

	//SWD_IO_control();

	//IO8:01 IO7:00 IO6:00 IO5:00 IO4:10 IO3:00 IO2:00 IO1:00
	//Bit[15:12]:0000 Bit[11]:1(LSB) Bit[10]:0(SD1 open drain) Bit[9]:0(SD0 open drain) Bit[8]:1(SCK push/pull)
	//Bit[7:4]:3(IO4) Bit[3:2]:11(T3) Bit[1:0]:10(LHHL)
	REG_BUSLAYER_BSW0 = BSW0_RD;
	REG_BUSLAYER_BSW1 = 32;		//32 pulse
	REG_BUSLAYER_RUN;
	do
	{
		ret = REG_BUSLAYER_BSR0;
	}
	while (!(ret&1));

	R_Dara = REG_BUSLAYER_BSR1;

	REG_BUSLAYER_BSW0 = BSW0_RD;
	REG_BUSLAYER_BSW1 = 1;		//1 pulse parity
	REG_BUSLAYER_RUN;
	do
	{
		ret = REG_BUSLAYER_BSR0;
	}
	while (!(ret&1));

	MyTrn_Bit();

	return R_Dara;
}

unsigned int MySWD_RData_FIFO(void)
{
	unsigned int ret = 0, R_Dara;

	//SWD_IO_control();

	//IO8:01 IO7:00 IO6:00 IO5:00 IO4:10 IO3:00 IO2:00 IO1:00
	//Bit[15:12]:0000 Bit[11]:1(LSB) Bit[10]:0(SD1 open drain) Bit[9]:0(SD0 open drain) Bit[8]:1(SCK push/pull)
	//Bit[7:4]:3(IO4) Bit[3:2]:11(T3) Bit[1:0]:10(LHHL)
	REG_BUSLAYER_BSW0 = BSW0_RD;
	REG_BUSLAYER_BSW1 = 0x80000020;		//32 pulse
	REG_BUSLAYER_RUN;
	do
	{
		ret = REG_BUSLAYER_BSR0;
	}
	while (!(ret&1));

	R_Dara = REG_BUSLAYER_BSR1;

	ret = REG_CMP_RESULT;
	ret = REG_CMP_RESULT;

	REG_BUSLAYER_BSW0 = BSW0_RD;
	REG_BUSLAYER_BSW1 = 1;		//1 pulse parity
	REG_BUSLAYER_RUN;
	do
	{
		ret = REG_BUSLAYER_BSR0;
	}
	while (!(ret&1));

	MyTrn_Bit();

	return R_Dara;
}


void MySWD_WData(unsigned Data)
{
	unsigned int ret = 0, parity_bit;

	//SWD_IO_control();
	unsigned int v, cnt =0; // 32-bit word

//	MyTrn_Bit();

	v = Data;

	while(v != 0){
		parity_bit ^= (v & 1);
		v = v >> 1;
	}

	MyTrn_Bit();

	MyBusLayer_Output(32, Data);
	MyBusLayer_Output(1,  parity_bit);
	MyBusLayer_Output(0,  1);
}

void MySWD_Dummy(unsigned int Dummy_bit)
{
	unsigned int ret = 0;

	SWD_IO_control();
	MyBusLayer_Output(Dummy_bit,  0x0);
	MyBusLayer_Output(0,  1);
}

void MyTrn_Bit(void)
{
	MyBusLayer_Output(1,  1);
}
void MyBusLayer_Output(unsigned int cnt, unsigned int data) //v102 new
{
	unsigned int ret = 0;
	//IO8:01 IO7:00 IO6:00 IO5:00 IO4:10 IO3:00 IO2:00 IO1:00
	//Bit[15:12]:0000 Bit[11]:1(LSB) Bit[10]:0(SD1 open drain) Bit[9]:1(SD0 push/pull) Bit[8]:1(SCK push/pull)
	//Bit[7:4]:3(IO4) Bit[3:2]:00(T0) Bit[1:0]:00(LLHH)
	REG_BUSLAYER_BSW0 = BSW0_WR;
	REG_BUSLAYER_BSW1 = cnt;
	REG_BUSLAYER_BSW2 = data;
	REG_BUSLAYER_RUN;
	do
	{
		ret = REG_BUSLAYER_BSR0;
	}
	while (!(ret&1));
}

