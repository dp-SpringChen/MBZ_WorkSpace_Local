/*
 * jtag_op.h
 *
 *  Created on: 2022¦~8¤ë15¤é
 *      Author: Spring.Chen
 */

#ifndef SRC_JTAG_OP_H_
#define SRC_JTAG_OP_H_

enum tapState_t{
	TEST_LOGIC_RESET=0,
	RUN_TEST_IDLE=0x1,
	SELECT_DR_SCAN=0x2,
	CAPTURE_DR=0x3,
	SHIFT_DR=0x4,
	EXIT1_DR=0x5,
	PAUSE_DR=0x6,
	EXIT2_DR=0x7,
	UPDATE_DR=0x8,
	SELECT_IR_SCAN=0x12,
	CAPTURE_IR=13,
	SHIFT_IR=14,
	EXIT1_IR=15,
	PAUSE_IR=16,
	EXIT2_IR=17,
	UPDATE_IR=18,
	UNKNOWN=999
};


#endif /* SRC_JTAG_OP_H_ */
