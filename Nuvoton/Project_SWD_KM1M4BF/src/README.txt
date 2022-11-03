

- KM1M4BF is ARM-M4 core, SWDID=(0x2BA01477)
- KM1M4BF VDD50: Can accept 3.3V & 5V, use 3.3V implement
  Speed could up to 5MHz (mbz br= 0x00010004)
- KM1M7AF VDD50 has to use 5.5V, with level shift
  Speed up to 2.5Mhz

- KEYCODE: 16-bytes for security
  a. [FLASH OPTION].[KEYCODE0~3]: for Program 
  		KM1M4BF: (264K@ 0x0003FFD0) (136K@ 0x0001FFD0)
  		KM1M7AFxyN: (512KB@ 0x0087EFD0)
  		KM1M7AFxyM: (384KB@ 0x0085EFD0)
  		KM1M7AFxyK: (256KB@ 0x0083EFD0)
  b. Authentication (Both for KM1M4BF & KM1M7AF) 
  	1. Write KEYCODE0 value to 0xF0102000 register
	2. Write KEYCODE1 value to 0xF0102004 register
	3. Write KEYCODE2 value to 0xF0102008 register
	4. Write KEYCODE3 value to 0xF010200C register

- If Security KEYCODE programmed. MUST use KEYCODE write to 
  authentication register to unlock. After unlock, can be erase the LSI, 
  Also erase FLASH_OPTION KEYCODE value. 

- SWDID:
  a. KM1M4BFx is ARM Cortex-M4 core, IDCODE = 0x2BA01477 
  b. KM1M7AFx is ARM Cortex-M7 core, IDCODE = 0x0BD11477

IDCODE Description:  
// REVISION, bits[31:28]
// 	- Revision code.
//	  The meaning of this field is IMPLEMENTATION DEFINED
// PARTNO, bits[27:20]
//	- Part Number for the DP.
// 	  This value is provided by the designer of the DP and must not be changed.
// Bits[19:17]
//	- Reserved, RES0.
// MIN, bit[16]
// 	- MINDP functions implemented:
//		- 0b0 Transaction counter, Pushed-verify, and Pushed-find operations are implemented.
//		- 0b1 Transaction counter, Pushed-verify, and Pushed-find operations are not implemented.
// VERSION, bits[15:12]
//	- Version of the DP architecture implemented. Permitted values are:
//		- 0x0 Reserved. Implementations of DPv0 do not implement DPIDR.
//		- 0x1 DPv1 is implemented.
// 		- 0x2 DPv2 is implemented.
//		- All remaining values are reserved.
// DESIGNER, bits[11:1]
//	- Code that identifies the designer of the DP.
//	- This field indicates the designer of the DP and not the implementer,
//	  except where the two are the same.
//	- To obtain a number, or to see the assignment of these codes,
//	  contact JEDEC http://www.jedec.org.
//	- A JEDEC code takes the following form:
//		- A sequence of zero or more numbers, all having the value 0x7F.
//		- A following 8-bit number, that is not 0x7F, and where bit[7] is an odd parity bit.
// 	- For example, Arm Limited is assigned the code 0x7F 0x7F 0x7F 0x7F 0x3B.
//  - The encoding that is used in the DPIDR is as follows:
//		- The JEP106 continuation code, DPIDR bits[11:8],
// 		  is the number of times that 0x7F appears before the final number.
//	- For example, for Arm Limited this field is 0x4.
//		- The JEP106 identification code, IDR bits[7:1],
//		  equals bits[6:0] of the final number of the JEDEC code.
// 	- For example, for Arm Limited this field is 0x3B.
// Bit[0] RAO.
  
經讀取  WDTCTR1.WDCEN = 1; Watchdog is enable
且 WDTBC Watchdog Timer Binary Counter (0x4000400C) 是 Counting 的. 
因燒錄時間過長, 故在 Program 4K 後, 加 WDTCLR Watchdog Timer Clear Register
(0x40004008) = 0, clear counter, 避免中途 over flow. 


