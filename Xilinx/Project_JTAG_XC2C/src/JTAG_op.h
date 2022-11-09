/*
 * JTAG_op.h
 *
 *  Created on: 2022¦~7¤ë8¤é
 *      Author: Spring.Chen
 */

#ifndef SRC_JTAG_OP_H_
#define SRC_JTAG_OP_H_

#include "sp_def.h"

//
#define JTAG_SINGLE_TRST	0 		//
#define JTAG_SINGLE_TDI		1		// IO2 (Output)
#define JTAG_SINGLE_TMS		3		// IO4
#define JTAG_SINGLE_RST		4		//
#define JTAG_SINGLE_TDO		5		// IO6 (
#define JTAG_SINGLE_TCK		7		// IO8

#define SET_BAUDRATE(br) REG_BUSLAYER_BSW0_TICK=br

#define SPI_CS_DLY_TIME 50

#define MSB 0
#define LSB 1

#define IR 0
#define DR 1

#define BSW0_LSB 		(0x40C80F58)
#define BSW0_MSB 		(0x40C80758)
#define BSW0_DEFAULT 	BSW0_LSB

#define BSW0_MSB_LSB  	(0x00000800)

enum tapState_t{
TEST_LOGIC_RESET=0,
RUN_TEST_IDLE=1,
SELECT_DR_SCAN=2,
CAPTURE_DR=3,
SHIFT_DR=4,
EXIT1_DR=5,
PAUSE_DR=6,
EXIT2_DR=7,
UPDATE_DR=8,
SELECT_IR_SCAN=9,
CAPTURE_IR=10,
SHIFT_IR=11,
EXIT1_IR=12,
PAUSE_IR=13,
EXIT2_IR=14,
UPDATE_IR=15,
EXIT1= 16,
UNKNOWN=999
};

// Spartan-3 Generation Boundary-Scan Instructions - 6-bit
//#define REG_BITS	(6)
#define EXTEST			(0x00)	// Spartan-3 FPGA
#define IDCODE			(0x01)	// Enables shifting out of ID code.
#define USERCODE		(0xFD)	// Enables shifting out user code.
#define SAMPLE_PRELOAD	(0x03)	// Enables Boundary-Scan SAMPLE operation.
#define INTEST			(0x02)	// Enables Boundary-Scan INTEST operation.
#define HIGHZ			(0xFC)	// 3-state output pins while enabling BYPASS Register.
#define CLAMP			(0xFA)	// Forces data externally from the boundary scan outputs
								// and selects the one bit bypass register to be
								// connected between TDI and TDO.
#define BYPASS			(0xFF)	// Enables BYPASS.
#define ISC_SRAM_WRITE	(0xE6)	// To configure a specified address of the SRAM.
								// Selects ISC register to be connected between TDI and TDO.
#define ISC_ENABLE_OTF	(0xE4)	// Enters ISC mode in on-the-fly mode, which allows the IC to be in
								// normal operating mode while the IC EEPROM is re-programmed
#define ISC_ENABLE		(0xE8)	// Marks the beginning of ISC configuration. Full
								// shutdown is executed.
#define ISC_ENABLE_CLAMP	(0xE9)	// Requires preloading of Boundary-Scan Register.Enters ISC mode,
									// puts IC in disable mode.
									// Outputs clamp to state determined by data in Boundary-Scan Reg.
#define ISC_ERASE		(0xED)	// Bulk erases the IC EEPROM. Including DONE bits and Security bits
#define ISC_PROGRAM		(0xEA)	// Enables in-system programming.
#define ISC_NOOP		(0xE0)	// No operation.
#define ISC_READ		(0xEE)	// Used to read back configuration data
#define ISC_INIT		(0xED)	// Starts initialization process, moves data from the EEPROM to SRAM.
#define ISC_SRAM_READ	(0xE7)	// Reads a specific address from the SRAM. If security bit is
								// programmed, SRAM access is blocked.
								// normal operating mode while the IC EEPROM is re-programmed
#define ISC_DISABLE		(0xC0)	// Completes ISC configuration. Startup sequence is
								//     executed.
#define ISC_DISCHARGE 	(0xF0)	// Completes ISC configuration. Startup sequence is


#ifdef XC3C
// Spartan-3 Generation Boundary-Scan Instructions - 6-bit
#define REG_BITS	(6)
#define EXTEST		(0x00)		// Spartan-3 FPGA
#define SAMPLE		(0x01)		// Enables Boundary-Scan SAMPLE operation.
#define USER1		(0x02)		// Access user-defined register 1.
#define USER2		(0x03)		// Access user-defined register 2.
#define CFG_OUT		(0x04)		// Access the configuration bus for readback.
#define CFG_IN		(0x05)		// Access the configuration bus for configuration.
#define INTEST		(0x07)		// Enables Boundary-Scan INTEST operation.
#define USERCODE	(0x08)		// Enables shifting out user code.
#define IDCODE		(0x09)		// Enables shifting out of ID code.
#define HIGHZ		(0x0A)		// 3-state output pins while enabling BYPASS Register.
#define JPROGRAM	(0x0B)		// Equivalent to and has the same effect as PROGRAM.
#define JSTART		(0x0C)		// Clocks the startup sequence when Startup clock source
							//     is TCK (StartupClk:JtagClk).
#define JSHUTDOWN 	(0x0D)		// Clocks the shutdown sequence.
#define ISC_ENABLE	(0x10)		// Marks the beginning of ISC configuration. Full
							//     shutdown is executed.
#define ISC_PROGRAM	(0x11)		// Enables in-system programming.
#define ISC_NOOP	(0x14)		// No operation.
#define ISC_READ	(0x15)		// Used to read back configuration data
#define ISC_DISABLE	(0x16)		// Completes ISC configuration. Startup sequence is
							//     executed.
#define ISC_DNA		(0x31)		// Extended Spartan-3A family FPGAs: Read Device DNA.
#define BYPASS		(0x3F)		// Enables BYPASS.

#endif

//====================================================================//
// TDI ¡÷ | IR[5] | IR[4]   | IR[3]       | IR[2]    | IR[1:0] | ¡÷TDO
//       | DONE  | INIT(1) | ISC_ENABLED | ISC_DONE |   0 1   |
//====================================================================//

//======================SM32P function======================//

#ifdef Confiuration_Reg
// Configuration Registers
#define CRC			(0x00)	// CRC Register (uses a 22-bit CRC checksum algorithm
							// to verify bitstream integrity during configuration)
#define	FAR_MAJ		(0x01)  // See Frame Address Registers (FAR_MAJ and
							// FAR_MIN), Block and Major
#define FAR_MIN		(0x02)	// See Frame Address Registers (FAR_MAJ and
							// FAR_MIN), Minor
#define FDRI		(0x03)	// Frame Data Register, Input (write configuration data
							// by loading WCFG command and loading FDRI)
#define FDRO		(0x04)	// Frame Data Register, Output register (read
							// configuration data and optionally captured flip-flop
							// data by loading RCFG command and then
							// addressing the FDRO)
#define CMD			(0x05)	// See Command Register (CMD)
#define CTL			(0x06)	// See Control Register (CTL)
#define MASK		(0x07)	// Masking Register for CTL (1 allows bit to be written
							// - default is all 0s)
#define STAT		(0x08)	// See Status Register (STAT)
#define LOUT		(0x09)	// Legacy Output Register (DOUT for serial daisy chain)
#define COR1		(0x0A)  // See Configuration Options Registers (COR1 and COR2)
#define COR2		(0x0B) 	// See Configuration Options Registers (COR1 and COR2)
#define PWRDN_REG	(0x0C)	// See Suspend Options Register (PWRDN_REG)
#define FLR			(0x0D)	// Frame Length Register (number of 16-bit words in
							// the length of a frame; 16 bits with first 6 reserved at 0)
#define IDCODE		(0x0E)	// Device ID Register; includes 16 most significant bits
							// of IDCODE (family and array codes)
#define SNOWPLOW	(0x0F)	// Not supported; default is all 0s
#define HC_OPT_REG	(0x10)	// See Housecleaning Options Register (HC_OPT_REG)
#define CSBO		(0x12)	// Asserts CSO_B Output for Parallel Daisy Chaining
#define GENERAL1	(0x13)	// 16 LSBs of MultiBoot Address - see ¡§MultiBoot Registers¡¨
#define GENERAL2	(0x14)	// 16 MSBs of MultiBoot Address - see ¡§MultiBoot Registers¡¨
#define MODE_REG	(0x15)	// MultiBoot Mode - see ¡§Configuration Mode Register (MODE_REG)¡¨
#define PU_GWE		(0x16)	// GWE Cycle Exiting Suspend Mode (10 bits)
#define PU_GTS		(0x17)	// GTS Cycle Exiting Suspend Mode (10 bits)
#define MFWR		(0x18)	// See Multiple Frame Write Register (MFWR)
#define CLK_FREQ	(0x19)	// CCLK Frequency Select for Master Modes (16 bits); 6
							// MSBs reserved and default to 000001; 10 LSBs default
							// to 0110111110
#define SEU_OPT		(0x1A)	// Post-Configuration CRC (POST_CRC) Options
#define EXP_SIGN	(0x1B)	// 32-bit Expected CRC Signature for POST_CRC
#define RDBJ_SIGN	(0x1C)	// 32-bit Calculated CRC Signature for POST_CRC

// Command Register (5-bit)
#define NULL 		(0x00)	// Null Command
#define WCFG		(0x01)	//Write Configuration Data: used prior to writing
							// configuration data to the FDRI.
#define MFWR		(0x02) 	// Multiple Frame Write: used to perform a write of
							// a single frame of data to multiple frame addresses.
#define LFRM		(0x03) 	//  Last Frame: Deasserts the GHIGH_B signal, activating
							// all interconnect.
							// The GHIGH_B signal is asserted with the AGHIGH command.
#define RCFG		(0x04)	// Read Configuration Data: used prior to reading
							// configuration data from the FDRO.
#define START		(0x05)	// Begin Startup Sequence: initiates the startup sequence.
							// The startup sequence begins after a successful CRC check
							// and a DESYNC command are performed.
#define RCAP		(0x06)	// Reset Capture: resets the CAPTURE signal after performing
							// readback capture in single-shot mode.
#define RCRC		(0x07)	// Reset CRC: resets the CRC register
#define AGHIGH		(0x08)	// Assert GHIGH_B Signal: places all interconnect in a high-Z state
							// to prevent contention when writing new configuration data.
							// This command is only used in shutdown reconfiguration.
							// Interconnect is reactivated with the LFRM command.
#define GRESTORE	(0x0A)	// Pulse the GRESTORE Signal: sets/resets (depending on user
							// configuration) IOB and CLB flip-flops.
#define SHUTDOWN	(0x0B)	// Begin Shutdown Sequence: initiates the shutdown sequence,
							// disabling the device when finished.
							// Shutdown activates on the next successful CRC check or
							// RCRC instruction (typically an RCRC instruction).
#define GCAPTURE 	(0x0C)	// Pulse GCAPTURE: loads the readback capture cells with
							// the current register states
#define DESYNC		(0x0D)  // Reset DALIGN Signal: used at the end of configuration to
							// desynchronize the device. After de-synchronization,
							// all values on the configuration data pins are ignored.
#define REBOOT		(0x0E)	// MultiBoot operation
#endif

#define SC3SAN_TCKLEN	(16)

#define SECTOR_PROTECT_ERASE4B		(0x3D2A7FCF)
#define	SECTOR_PROTECT_PROGRAM4B	(0x3D2A7FFC)
#define SECTOR_PROTECT_ENABLE4B		(0x3D2A7FA9)
#define SECTOR_PROTECT_DISABLE4B	(0x3D2A7F9A)
#define SECTOR_LOCKDOWN_PROGRAM4B	(0x3D2A7F30)
#define ISF_MAGIC_CODE				(0x59A659A6)
#define PAGE_PROG_WITH_ERASE1B		(0x82)
#define PAGE_ERASE1B				(0x81)
#define POWER_OF_2_MODE4B			(0x3D2A80A6)
#define DEFAULT_ADDR_MODE4B			(0x3D2A80A7)
#define SECURITY_PROGRAM4B			(0x9B000000)

#define SECURITY_LENGTH				(128)
#define SECURITY_USER_LENGTH		(64)

#define LASTBIT			(1)

u32 g_OnStat;	// Current JTAG TAP location

u16 g_EnFlag;	// User setting, Bit[0]: Security; Bit[1]: Protection; Bit[2]: Lockdown
u32 gPowerOf2_Mode;	// Device, 0: Default Mode, 1: Powe-Of-2 Mode
u32 gDevPageSize;	// Device, StatusRegister1[0]
u32 gPageAddr;		// 0: 264/256, 1: 528/512

#endif /* SRC_JTAG_OP_H_ */
