# ABadAvatar ROP Chain Analysis

## Overview

This document analyzes the ROP chain in the hacked Xbox 360 gamer profile before it pivots to Stage 2. The analysis is based on reading the raw binary at:

```
C:\Users\User\Downloads\ABadAvatar-publicbeta1.0\Content\E0002FF78DFBDE7B\FFFE07D1\00010000\E0002FF78DFBDE7B
```

**File Size:** 335,872 bytes (328 KB)

---

## Profile Structure

| Offset | Content |
|--------|---------|
| 0x00000 | STFS CON header ("CON ") |
| 0x0D000 | STFS file table |
| 0x2A000 | **STRB magic** - Avatar asset starts |
| 0x2A048 | **Size field = 0x20CA** (manipulated) |
| 0x2A060 | Trigger region (crafted compressed data) |
| 0x2C200 | **ROP chain starts** (STRB + 0x2200) |
| 0x2E380 | Data segment with strings |

---

## Exploit Trigger Mechanism

1. STRB size field at offset 0x2A048 is set to **0x20CA** (8394 bytes)
2. Actual data is larger (~0x2BB2 / 11186 bytes in clean avatar)
3. When dashboard decompresses with wrong size, it **overflows into ROP chain** at STRB+0x2200

---

## ROP Chain Structure (at file offset 0x2C200)

### Key Addresses Used

| Address | Purpose |
|---------|---------|
| 0x800664B0 | `__restgprlr_31` - Stack pivot gadget |
| 0x800631A0 | Secondary gadget |
| 0x8007B0AC | `call_func_dispatch` - Function call dispatcher |
| 0x43670000 | Stage1Address - Where ROP chain is copied |
| 0x43570000 | RuntimeDataSegmentAddress - Data segment destination |
| 0x43270000 | Second stage chain address |
| 0x43AB9C34 | RawFileAddress - Source data in heap |

### Placeholder Markers

These appear throughout the ROP chain as register fillers:

| Marker | ASCII |
|--------|-------|
| 0x31313131 | `11111111` |
| 0x24242424 | `$$$$$$$$` |
| 0x25252525 | `%%%%%%%%` |
| 0x26262626 | `&&&&&&&&` |
| 0x27272727 | `''''''''` |
| 0x28282828 | `((((((((` |
| 0x29292929 | `))))))))` |
| 0x69696969 | `iiii` |
| 0x30303030 | `00000000` |

---

## Function Calls Before Stage 2

### Call #1: memcpy (Initial Copy)

**File Offset:** 0x2C2E0
**Function Address:** `0x8172D590`

```
Source:      0x43AB9C34 (RawFileAddress + chain offset)
Destination: 0x43670000 (Stage1Address)
Size:        0x8000 (32KB)
```

**Purpose:** Copies the ROP chain and initial data from the heap (where avatar data landed) to a known fixed address for reliable execution.

---

### Call #2: memcpy (Data Segment Copy)

**File Offset:** 0x2C450
**Function Address:** `0x8172D590`

```
Source:      0x43672014 (Stage1Address + data offset)
Destination: 0x43570000 (RuntimeDataSegmentAddress)
Size:        0x01C0 (448 bytes)
```

**Purpose:** Copies the data segment (containing strings and parameters) to RuntimeDataSegmentAddress for later use.

---

### Call #3: ObCreateSymbolicLink (Mount USB)

**File Offset:** 0x2C550
**Function Address:** `0x921875C0`

```
R3: 0x43570014 → "\System??\PAYLOAD:"
R4: 0x43570000 → "\Device\Mass0\BadUpdatePayload"
```

**Purpose:** Creates a symbolic link so that `PAYLOAD:` resolves to `\Device\Mass0\BadUpdatePayload` on USB. This allows the exploit to load files from USB using the PAYLOAD: prefix.

---

### Call #4: Unknown Function

**File Offset:** 0x2C6B0
**Function Address:** `0x817A27B0`

```
R3: 0x43570098 (pointer to string in data segment)
R4: 0x43672010 (Stage1Address + offset)
```

**Purpose:** Likely a file operation (NtOpenFile or similar) to open the Stage 2 binary.

---

### Call #5: Unknown Function

**File Offset:** 0x2C880
**Function Address:** `0x819D88A8`

**Purpose:** Likely NtReadFile or similar - reads Stage 2 into memory.

---

### Call #6: Unknown Function

**File Offset:** 0x2C8F8
**Function Address:** `0x816ABA5C`

```
R3: 0x43570088 (pointer in data segment)
```

**Purpose:** Possibly NtClose or another file operation.

---

### Call #7: Unknown Function

**File Offset:** 0x2C958
**Function Address:** `0x81922120`

```
R3: 0x4357009C (pointer in data segment)
```

**Purpose:** Unknown - possibly related to setting up Stage 2 execution.

---

### Final: Stack Pivot to Stage 2

After all the above calls, the ROP chain pivots execution to:

```
Address: 0x43270000 (second_stage_chain_address)
```

This is where Stage 2 (loaded from `PAYLOAD:\BadUpdateExploit-2ndStage.bin`) takes over.

---

## Data Segment Strings (at file offset 0x2E380)

| Offset | String |
|--------|--------|
| 0x2E380 | `\System??\PAYLOAD:` |
| 0x2E394 | `\Device\Mass0\BadUpdatePayload` |
| 0x2E3C4 | `\System??\Flash:` |
| 0x2E3D8 | `\Device\Flash` |
| 0x2E424 | `PAYLOAD:\BadUpdateExploit-2ndStage.bin` |
| 0x2E480 | `\Device\Flash\GamerProfile.xex` |
| 0x2E4B4 | `PAYLOAD:\BadUpdateExploit-3rdStage.bin` |
| 0x2E4F8 | `PAYLOAD:\test.bin` |
| 0x2E5D0 | `xam.xex` |
| 0x2E5E4 | `PAYLOAD:\BadUpdateExploit-3rdStage.bin` |
| 0x2E610 | `PAYLOAD:\default.xex` |
| 0x2E6C0 | `Flash:\bootanim.xex` |

---

## Execution Flow Summary

```
1. Avatar loaded by dashboard
2. STRB decompression overflows due to manipulated size field (0x20CA)
3. Overflow overwrites return address, redirecting to ROP chain at STRB+0x2200

ROP Chain Execution:
├── memcpy: Copy ROP chain to 0x43670000 (Stage1Address)
├── memcpy: Copy data segment to 0x43570000 (RuntimeDataSegmentAddress)
├── ObCreateSymbolicLink: Create PAYLOAD: → \Device\Mass0\BadUpdatePayload
├── File operations: Open and read Stage 2 from USB
│   ├── 0x817A27B0 (open?)
│   ├── 0x819D88A8 (read?)
│   ├── 0x816ABA5C (close?)
│   └── 0x81922120 (setup?)
└── Stack pivot to 0x43270000 (Stage 2)

Stage 2 takes over from here...
```

---

## USB Payload Files Required

These files must be present in `\BadUpdatePayload\` on USB:

| File | Purpose |
|------|---------|
| BadUpdateExploit-2ndStage.bin | Stage 2 - loaded by avatar ROP chain |
| BadUpdateExploit-3rdStage.bin | Stage 3 - loaded by Stage 2 |
| BadUpdateExploit-4thStage.bin | Stage 4 - final payload |
| update_data.bin | Update data for exploit |
| xke_update.bin | XKE update data |

---

## Target Information

- **Dashboard Version:** 17559
- **Exploit Type:** Avatar STRB buffer overflow
- **Entry Point:** Size field manipulation causes heap overflow into ROP chain
