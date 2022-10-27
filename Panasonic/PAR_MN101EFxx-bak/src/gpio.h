#ifndef _JTAG_H
#define _JTAG_H

#include "sp_def.h"

//
#define PAR_GPIO_NRST	0 		//	IO1
#define PAR_GPIO_MCLK	1		//  IO2
#define PAR_GPIO_MMOD	3		//  IO4
#define PAR_GPIO_NWE	4		//  IO5
#define PAR_GPIO_NRE	5		//  IO6

struct PAR_GPIO_ST
{
	u32 NRST:1;
	u32 MCLK:1;
	u32 IO3:1;
	u32 MMOD:1;
	u32 NWE:1;
	u32 NRE:1;
	u32 IO7:1;
	u32 IO8:1;
	u32 Reserved:24;
};

typedef union
{
	u32 All;
	struct PAR_GPIO_ST Bit;
} PAR_GPIO_U;

PAR_GPIO_U g_ParGPIOCtrl;

#define HI 	(1)
#define LO 	(0)

#define CMD_CONTACT_CHECK		(0x00)
#define CMD_READ_STATUS			(0x01)
#define CMD_SECTOR_READ			(0x02)
#define CMD_SECTOR_ERASE		(0x03)
#define CMD_BLANK_CHECK			(0x04)
#define CMD_SECTOR_PROTECT		(0x05)
#define CMD_READ				(0x0A)
#define CMD_PROGRAM				(0x0B)
#define CMD_KEY_PROGRAM			(0x0C)
#define CMD_KEY_CHECK			(0x0D)
#define CMD_SUM_VERIFY			(0x0E)
#define CMD_CONTACT_CHECK_BAR	(0x0F)
#define CMD_RESULT_MASK			(0x80)

#define REG_GPIO_ADDRESS			*(volatile unsigned int *)(PERIPHERAL_BASE + 0x48)
#define REG_GPIO_DATA				*(volatile unsigned int *)(PERIPHERAL_BASE + 0x4C)

#define SET_BAUDRATE(br) REG_BUSLAYER_BSW0_TICK=br

#define BSW0_LSB 		(0x40C80F58)
#define BSW0_MSB 		(0x40C80758)
#define BSW0_DEFAULT 	BSW0_LSB


#define BSW0_MSB_LSB  	(0x00000800)

/*
#define    TEST_LOGIC_RESET	0
#define    RUN_TEST_IDLE	1
#define    SELECT_DR_SCAN	2
#define    CAPTURE_DR		3
#define    SHIFT_DR			4
#define    EXIT1_DR			5
#define    PAUSE_DR			6
#define    EXIT2_DR			7
#define    UPDATE_DR		8
#define    SELECT_IR_SCAN	9
#define    CAPTURE_IR		10
#define    SHIFT_IR			11
#define    EXIT1_IR			12
#define    PAUSE_IR			13
#define    EXIT2_IR			14
#define    UPDATE_IR		15
#define    UNKNOWN			999
*/

#define    TLR_STAT		0
#define    RTI_STAT		1
#define    EXIT_STAT	2

u32 g_OnStat;

void test_control(void);
void JTAG_IO_control(void);

void TCK_pulse(unsigned int cnt);

void JTAG_Select_Scan(unsigned int mode);
u32 JTAG_Shift(u32 BitMode, u32 EndBit, u32 bit_length, u32 para);
void JTAG_Update(unsigned int mode);

#endif

