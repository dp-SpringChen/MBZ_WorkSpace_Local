/*
 * bdm.h
 *
 *  Created on: 2022¦~8¤ë9¤é
 *      Author: Spring.Chen
 */

#include "MicroBlazeCore.h"
#include "sp_def.h"

#ifndef SRC_BDM_H_
#define SRC_BDM_H_

#define BDM_BKGD	5 		//	IO6
#define BDM_RESET	6		//  IO7
#define BDM_IO3_5V	2		//  IO3

enum eBDM
{
	BDM_BKGD_IO = (1<<BDM_BKGD),
	BDM_RESET_IO = (1<<BDM_RESET),
	BDM_IO3_5V_IO = (1<<BDM_IO3_5V)
};

#define BDM_RST_HI 		SET_PORT(BDM_RESET)
#define BDM_RST_LO 		CLEAR_PORT(BDM_RESET)
#define BDM_BKGD_HI 	SET_PORT(BDM_BKGD)
#define BDM_BKGD_LO 	CLEAR_PORT(BDM_BKGD)
#define BDM_IO3_5V_HI 	SET_PORT(BDM_IO3_5V)
#define BDM_IO3_5V_LO 	CLEAR_PORT(BDM_IO3_5V)
#define BSW0_BDM_OUTCFG		(0x48000151) // (0x08000057)
#define BSW0_BDM_INCFG 		(0x40000151) // (0x00000057)
#define BSW0_BDM_INCFG_LSB  (0x40000951) // (0x00000057)

#define SET_BAUDRATE(br) REG_BUSLAYER_BSW0_TICK=br

#define BR_BDM_CLK	0x00010012 // 0x00010015 	// tick = 250ns (250*4=1us) for 1MHz

u32 g_BusTime;

#endif /* SRC_BDM_H_ */
