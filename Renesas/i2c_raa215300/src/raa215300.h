/*
 * raa215300.h
 *
 *  Created on: 2022¦~5¤ë12¤é
 *      Author: Spring.Chen
 */

#ifndef RAA215300_H_
#define RAA215300_H_

#define tEE_WRITE			300		// ms
#define tProgramTimeOut		12		// ms

// (0x6F<<1) '1101111x' for 0x00~0x13 register write access
// Set in register 0x0F
// #define RTC_SLAVE_ADDR		(0xDE)		// RTC Slave, Write=0xDE
u32 RTC_SLAVE_ADDR = 0x6F;
// (0x12<<1) '0010010x' for 0x14~0xff register write access and all register read access
// Set in register 0x0E
// #define MAIN_SLAVE_ADDR		(0x24)		// MAIN Slave, Write=0x24, Read=0x25
#define DEF_MAIN_SLAVE_ADDR		(0x12)
u32 MAIN_SLAVE_ADDR = DEF_MAIN_SLAVE_ADDR;

// Should be implement in Config of Dediware
#define NON_USED_TYPE 	(0)			// Non Used
#define R_TYPE 			(1)			// Read Only
#define R_W_TYPE		(2)			// RW, Non EEPROM
#define R_W_E_TYPE 		(3)			// RW, EEPROM

u8 g_RegType[0xff] = {0};			// Value default = 0.
u8 g_RegBuf[0xff];
#define RANGE(i, a, b) 			((i >= a && i <= b))

void Init_RegType(void)
{
	u32 i;

	for (i = 0; i <= 0xff; i++)
	{
		if (RANGE(i, 0, 0x13) || RANGE(i, 0x59, 0x5E) || RANGE(i, 0x6D, 0x6E) || i == 0x7F|| RANGE(i, 0x83, 0x85) || i == 0x95)
			g_RegType[i] = R_W_TYPE;
		else if (RANGE(i, 0x1E, 0x58) || RANGE(i, 0x64, 0x6C) || RANGE(i, 0x6F, 0x7D) || i == 0x80 || RANGE(i, 0x86, 0x8F) || i == 0x90 || RANGE(i, 0xB0, 0xB1))
			g_RegType[i] = R_W_E_TYPE;
		else if (RANGE(i, 0x5F, 0x63) || i == 0x7E || RANGE(i, 0x81, 0x82) || RANGE(i, 0xF7, 0xF8))
			g_RegType[i] = R_TYPE;
		else
			g_RegType[i] = NON_USED_TYPE;
	}
}

// Register address
#define FAULT_LATCHED_STATUS6 	(0x5E)
#define BIT4_NVM_ERROR_LATCHED	(0x10)
#define CHIP_ID 				(0xF7)
#define EEPROM_CONTROL			(0xFF)
#define WRITE_START				(0x02)
#define WRITE_END				(0x0)


#define MAIN_SLAVE_ADDR_REG		(0x1E)

/*
typedef union {
	struct REG_0X5E
	{
		u8 OTP_WARN_Latched:1;
		u8 OTP_Latched:1;
		u8 WDT_ERROR_Latched:1;
		u8 CRST_Triggered_Latched:1;
		u8 NVM_Error_Latched:1;				// 0: Default; 1: ECC uncorrectable error detected or insufficient EEPROM voltage
		u8 AVDD_UVLO_Latched:1;
		u8 VREFIN_UVLO_Latched:1;
		u8 Pgood_CCBAT_Latched:1;
	};
	u8 all;
} unFault_Latche_dStatus_6;

typedef union {
	struct REG_0X83
	{
		u8 EE_Bank0_ECC_Corrected:1;
		u8 EE_Bank1_ECC_Corrected:1;
		u8 EE_Bank2_ECC_Corrected:1;
		u8 EE_Bank3_ECC_Corrected:1;
		u8 EE_Bank4_ECC_Corrected:1;
		u8 EE_Bank5_ECC_Corrected:1;
		u8 EE_Bank6_ECC_Corrected:1;
		u8 EE_Bank7_ECC_Corrected:1;
	};
	u8 all;
} unECC_Detail_1;

typedef union {
	struct REG_0X84
	{
		u8 EE_Bank0_ECC_Error:1;
		u8 EE_Bank1_ECC_Error:1;
		u8 EE_Bank2_ECC_Error:1;
		u8 EE_Bank3_ECC_Error:1;
		u8 EE_Bank4_ECC_Error:1;
		u8 EE_Bank5_ECC_Error:1;
		u8 EE_Bank6_ECC_Error:1;
		u8 EE_Bank7_ECC_Error:1;
	};
	u8 all;
} unECC_Detail_2;

//
typedef union {
	struct REG_0X85
	{
		u8 EE_Error_Latched:1;
		u8 Valid_EE_Data:1;
		u8 Reserved:6;
	};
	u8 all;
} unEE_Detail;

// [0]: 0: Do Nothing, 1= Recall all the data from EEPROM and write to the register. Set bit LOW after loading done.
// [1]: 0= Do Nothing, 1= Write register data to EEPROM (customer banks), Set bit LOW after write done.
typedef union {
	struct REG_0XFF
	{
		u8 EE_Read:1;
		u8 Write_EEPROM_Customer:1;
		u8 Reserved:6;					// [3:2] = 0;
	};
	u8 all;
} unEEPROM_Control;
*/

#endif /* RAA215300_H_ */
