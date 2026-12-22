# CMS32 SWD 燒錄：CPU Halt 問題整理與正常流程

2026-12-22

## 摘要

CMS32（Cortex-M0+）SWD 燒錄器現在每次上電都能在 customer code 執行第一條指令前停住 CPU，loop test 全部通過。正式版為 `Project_SWD_CMS32` 的 commit `9325a72`（分支 `swd-cms32-fast-halt`）。

**問題：** 燒錄並 Verify 通過後，重新讀取時 0xFE00 附近出現資料。原因是 customer firmware（`fw_v0.1.3.hex`）開機時會檢查 0xFE00：沒有有效記錄（簽章 `"TMLB"` = 0x424C4D54）就自行 erase 並寫入一筆預設記錄。燒錄器只要讓 CPU 跑到 main，flash 就會被改寫，之後比對必定錯誤，只能重新 Erase 才能恢復。

**結論：** 主因是 SWD 傳輸在收到 WAIT 後重試時少了 turnaround 時脈，連線因此失去同步，halt 時好時壞。修正這點並把 halt 改為「放開 nRST 後立即重新連線 + halt」後，CPU 都停在 reset 向量（`DFSR = 0x09`）。另外修正了 stack 溢出與 CRC 未重設兩個 MicroBlaze 端的問題。

## 找到的錯誤

共 8 項，依影響程度排序。第 1、2 項是 SWD 連線不穩的根本原因，第 6、7 項是 MicroBlaze 端的問題，與 SWD 無關，但會造成 ReadID 卡住與第一次 loop 失敗。

| # | 錯誤 | 現象 | 修正 |
| --- | --- | --- | --- |
| 1 | `Write_Tranfer()` / `Read_Tranfer()` 在 ACK 不是 OK 時直接重送請求，少了 turnaround 時脈 | 重試的請求都早了 1 bit，晶片解析失敗、SWD 失去同步。看起來像「AP 卡死」，ReadID 突然失敗，同一份 code 時好時壞 | ACK 不是 OK 時，先送 `Trn_Bit()` 再重試 |
| 2 | DP ABORT 寫 `0x1E`，沒有設 DAPABORT（bit0） | 卡住的 AP 存取無法取消，之後一直回 WAIT | ABORT 改為 `0x1F` |
| 3 | `InitSequence()` 判斷寫反：`if (ResetSwdStatus()) return FUNC_PASS;`（`FUNC_PASS` = 0） | halt 失敗反而回報成功，且 nRST 一直拉低，掩蓋了 halt 失敗 | 改為 `== FUNC_PASS` |
| 4 | 放開 nRST 後等 5ms 才下 halt | customer code 有時間跑到 main，自行寫入 0xFE00 | 放開 nRST 後立刻進入「重新連線 + halt」迴圈（fast halt） |
| 5 | halt 後清掉 `DEMCR.VC_CORERESET` | 之後任何 reset（watchdog、低電壓）customer code 都會直接執行 | 整個 session 都保持啟用 |
| 6 | `DL_IC_Info()` 在 stack 上宣告 2KB 陣列，stack 只有 1KB（`_STACK_SIZE = 0x400`） | 蓋掉 `mbz_ic_info`、`sram` 等全域變數，`uiIdLength` 變成亂數，ReadID 卡在 `memcpy` | 換成新版範本，資料直接寫進 `mbz_ic_info`；ReadID 的 `memcpy` 長度限制在 4 byte |
| 7 | Program 開始前沒有重設 CRC 模組：`FifoControl()` 寫 `0xC422 → 0x4422`，只重設比對模組 | 開機後第一次 loop 的 checksum 錯誤（實測 `0x3A5C`，正確應為 `0x64FC`） | initchip 讀完 IC info 後呼叫 `ClearDFifoBreakdown()` |
| 8 | `DHCSR` 寫 `0xA05F0023`，多設了 `C_SNAPSTALL` | Cortex-M0+ 沒有這個位元（影響不大） | 改為 `0xA05F0003` |

第 6 項的新版範本仍有一個單位問題：`if (Length > sizeof(IC_INFO))` 中 `Length` 以 word 計，`sizeof` 以 byte 計。host 送的 IC info 超過 28 個 word 時會蓋到後面的 `sram`。建議改為 `sizeof(IC_INFO) / sizeof(unsigned short)`。

## 之後要避免的做法

以下做法在除錯過程中試過，都讓情況變糟：

- **放開 nRST 後立刻存取 AP，卻沒有重新做 line reset。** 晶片開機期間 SWD 不穩，連線會失去同步，連 ReadID 都失敗。現在的 fast halt 每次重試都先做 line reset 並讀 IDCODE。
- **nRST 拉低期間對 AP 讀寫失敗後沒有處理。** 錯誤旗標和卡住的存取會留下來，影響之後所有存取。每次重新連線都要寫 ABORT `0x1F`。
- **把 DP 的 IDCODE 讀得到當成連線正常。** IDCODE 只經過 DP，AP（記憶體）可能早已卡住。判斷 halt 是否成功要讀 `DHCSR` 的 S_HALT（bit17），並排除回傳值 `0x00000001`（`Read_Tranfer()` 失敗時的回傳值）。
- **一次同時改好幾個地方。** 出問題時無法判斷是哪一項造成的。應該一次改一項、上機驗證後再改下一項，並用 git checkpoint 保留每一個可運作的版本。
- **只看 host 的錯誤訊息。** host 只會顯示 Operation timeout 或 Invalid chip ID。MicroBlaze 的 UART Trace（`SWD_TRACE = 1`）和邏輯分析儀波形才找得到真正原因。

## SWD 正常流程：上電到 CPU halt

從上電到 CPU halt，nRST 全程拉低，直到 halt 設定完成才放開；放開後立刻重新連線並 halt。實測 fast halt 一到兩次就停住（`k` = 0～1）。

```
 ┌──────────────────────────────────────────────────────┐
 │ A. 上電                                              │
 │    nRST 先拉低，再 VddOn，等 50ms 讓電源穩定         │
 └──────────────────────────┬───────────────────────────┘
                            ▼
 ┌──────────────────────────────────────────────────────┐
 │ B. Line reset，切換到 SWD                            │
 │    JTAGToSWD()：≥50 個 1 → 0xE79E → ≥50 個 1 → idle  │
 └──────────────────────────┬───────────────────────────┘
                            ▼
 ┌──────────────────────────────────────────────────────┐
 │ C. 建立 debug 連線（nRST 仍拉低）                    │
 │    IDCODE = 0x0BC11477 → ABORT 0x1F → CTRL 0x50000000│
 │    等 STAT = 0xF0000000 → SELECT = 0 → CSW 0x23000012│
 └──────────────────────────┬───────────────────────────┘
                            ▼
 ┌──────────────────────────────────────────────────────┐
 │ D1. 設定 halt（nRST 仍拉低）                         │
 │    DHCSR = 0xA05F0003，DEMCR = 0x00000001            │
 └──────────────────────────┬───────────────────────────┘
                            ▼
 ┌──────────────────────────────────────────────────────┐
 │ D2. 放開 nRST，不等待                                │
 │    立刻進入 fast halt，customer code 沒有機會執行    │
 └──────────────────────────┬───────────────────────────┘
                            ▼
 ┌──────────────────────────────────────────────────────┐   100 次都失敗   ┌─────────────────────────────┐
 │ D3. Fast halt 迴圈（最多 100 次）                    │ ───────────────► │ 備援                        │
 │    line reset → IDCODE → ABORT/CTRL/SELECT/CSW       │                  │ 等 5ms → 寫 DHCSR / DEMCR   │
 │    寫 DHCSR、DEMCR → 讀 DHCSR，直到 S_HALT = 1       │                  │ 仍未停住：AIRCR = 0x05FA0004│
 └──────────────────────────┬───────────────────────────┘                  │ （SYSRESETREQ）→ 再 halt    │
                            ▼                                              └──────────────┬──────────────┘
 ┌──────────────────────────────────────────────────────┐                                 │
 │ E. CPU 停在 reset 向量                               │ ◄───────────────────────────────┘
 │    DHCSR = 0x03030003，DFSR = 0x09                   │
 │    整個 session 保持 VC_CORERESET                    │
 └──────────────────────────────────────────────────────┘
```

備援只在 fast halt 100 次都失敗時才會執行；正常情況下不會走到。

**關鍵點：**

1. **nRST 要在 VddOn 之前拉低。** 晶片一上電就處於 reset，customer code 沒有機會執行。
2. **line reset 後第一個動作必須是讀 IDCODE。** 沒讀 IDCODE，DP 不會接受其他存取。
3. **放開 nRST 後每次重試都要重新連線。** 晶片開機期間 SWD 可能失去同步，只有 line reset + IDCODE 能恢復；ABORT `0x1F` 同時取消 reset 期間卡住的 AP 存取。
4. **用 `DHCSR` 和 `DFSR` 判斷結果。** `DHCSR` 的 S_HALT（bit17）= 1 表示停住；`DFSR` = `0x09`（VCATCH + HALTED）表示停在 reset 向量，customer code 一條指令都沒執行。
5. **`VC_CORERESET` 整個 session 保持啟用。** 燒錄中途若被 watchdog 或低電壓 reset，CPU 仍會停在 reset 向量。

## SWD 傳輸規則

每一筆傳輸都是「請求 → turnaround → ACK」，之後依 ACK 分三種情況。重試前一定要先送 turnaround，否則請求會錯位 1 bit。

```
請求(8 bit) → turnaround → ACK(3 bit) ─┬─ OK + 寫入：turnaround → 資料 32 bit + parity
                                       ├─ OK + 讀取：資料 32 bit + parity → turnaround
                                       └─ WAIT / FAULT：turnaround → 重送請求
```

| 狀況 | 處理 |
| --- | --- |
| ACK = WAIT（2） | 送 turnaround 後重送同一個請求；一直 WAIT 就寫 ABORT `0x1F`（DAPABORT）取消卡住的存取 |
| ACK = FAULT（4） | 寫 ABORT 清除錯誤旗標後，才能繼續存取 AP |
| 沒有 ACK 或 ACK 是亂碼 | 連線已失去同步：line reset → 讀 IDCODE → 重新設定 ABORT / CTRL / SELECT / CSW |

**請求位元組（程式中使用的值）：**

| 請求 | 動作 | 暫存器 |
| --- | --- | --- |
| `0xA5` | 讀 DP | IDCODE |
| `0x81` | 寫 DP | ABORT |
| `0xA9` / `0x8D` | 寫 / 讀 DP | CTRL/STAT |
| `0xB1` | 寫 DP | SELECT |
| `0xBD` | 讀 DP | RDBUFF |
| `0xA3` | 寫 AP | CSW |
| `0x8B` | 寫 AP | TAR（位址） |
| `0xBB` / `0x9F` | 寫 / 讀 AP | DRW（資料） |

**記憶體讀寫：**

- 寫：TAR（`0x8B`）← 位址，DRW（`0xBB`）← 資料。
- 讀：TAR ← 位址，讀 DRW（`0x9F`），再讀 RDBUFF（`0xBD`）取得結果。AP 讀取是 posted，第一次讀 DRW 拿到的是前一筆的值。

## 版本記錄與除錯開關

正式版是 `9325a72`。每個 commit 都是上機驗證過的 checkpoint，要退回某一版時執行 `git checkout <commit> -- RD/Project_SWD_CMS32/src`。

| commit | 內容 | 驗證結果 |
| --- | --- | --- |
| `9325a72` | 正式版：關閉 Trace（`SWD_TRACE = 0`） | loop test 通過 |
| `34c9ce4` | 新版 `DL_IC_Info()` 範本，initchip 後重設 CRC | loop test 通過 |
| `ec6f192` | WAIT 後補 turnaround，DAPABORT，診斷輸出 | 單次全流程通過，loop 第一次 Program 失敗 |
| `7abbd97` | fast halt，攔住 customer code | 攔得住，但部分 device E/P/R 卡住 |

**除錯開關**（`src/ic_function.c` 開頭）：

- `SWD_TRACE = 0`：量產用。所有 `TraceString()` / `TraceHex32()` 和只為診斷而做的 SWD 讀取（`DFSR`、reset 期間的 `MEM[0]`、Verify 前的 `DHCSR`）都不編進程式，燒錄較快。
- `SWD_TRACE = 1`：除錯用。UART 印出 `DP-STAT`、`FastHalt k / DHCSR / conn`、`DFSR`、`P Finish ... crc` 等。正常時應看到 `DHCSR = 0x03030003`、`DFSR = 0x00000009`。
- `HALT_MODE_FAST = 1`（預設）：使用 fast halt；設為 0 會回到「放開 nRST 後等 5ms 再 halt」的舊流程，只用於比對測試。
