# ABadAvatar Velocity Injector Build

This folder contains everything needed to build the velocity_inject tools for the ABadAvatar Xbox 360 exploit.

## Purpose

These tools inject a modified avatar asset (containing a ROP chain exploit) into an Xbox 360 profile STFS container. The exploit targets dashboard version 17559.

## Prerequisites

You need the following installed:

### 1. MinGW-w64 (C++ Compiler)
- **Tested version:** mingw1310_64 (from Qt installer)
- **Download:** https://www.mingw-w64.org/ or via Qt installer
- **Expected path:** `C:\Qt\Tools\mingw1310_64\bin`

### 2. Qt 6.x (for QtCore library)
- **Tested version:** Qt 6.10.1
- **Download:** https://www.qt.io/download-open-source
- **Expected path:** `C:\Qt\6.10.1\mingw_64`

### 3. Botan 3.x (Cryptography library)
- **Download:** https://botan.randombit.net/
- **Expected path:** `C:\botan`
- Must include:
  - `C:\botan\include\botan-3\` (headers)
  - `C:\botan\lib\libbotan-3.a` (static library)
  - `C:\botan\bin\botan-3.dll` (runtime DLL)

## Directory Structure

```
build_velocity/
├── build_all.bat           # Main build script
├── run_inject.bat          # Run script with DLL paths
├── README.md               # This file
├── velocity_inject.cpp     # v1 - Original
├── velocity_inject_v2.cpp  # v2 - Standard injection
├── velocity_inject_v3.cpp  # v3 - Patches flags to 0
├── velocity_inject_v4.cpp  # v4 - Hardcoded block positions (recommended)
└── Velocity/               # XboxInternals library
    └── XboxInternals/
        ├── Stfs/           # STFS package handling
        ├── IO/             # File I/O
        ├── AvatarAsset/    # Avatar parsing
        └── build/
            └── XboxInternals-Win/
                └── release/
                    ├── libXboxInternals.a   # Prebuilt static library
                    └── XboxInternals.dll    # Prebuilt DLL
```

## Building

1. **Edit paths in `build_all.bat`** if your installations differ:
   ```batch
   set MINGW_PATH=C:\Qt\Tools\mingw1310_64\bin
   set QT_PATH=C:\Qt\6.10.1\mingw_64
   set BOTAN_PATH=C:\botan
   ```

2. **Run the build script:**
   ```
   cd build_velocity
   build_all.bat
   ```

3. **Output:** Creates `velocity_inject_v2.exe` and `velocity_inject_v4.exe`

## Usage

### Using run_inject.bat (recommended)
```batch
run_inject.bat v4 <clean_profile> <avatar_con> <output_profile>
```

### Direct execution
You must have DLLs in PATH:
```batch
set PATH=C:\Qt\Tools\mingw1310_64\bin;C:\Qt\6.10.1\mingw_64\bin;C:\botan\bin;%PATH%
velocity_inject_v4.exe clean_profile.bin modified_avatar.bin output_profile
```

## Version Differences

| Version | Description |
|---------|-------------|
| v1 | Original - basic injection |
| v2 | Improved - handles empty AvatarAssets folder |
| v3 | Patches FileNameLengthFlags to 0 |
| **v4** | **Hardcoded block positions** - forces StartingBlock=3, Flags=0x20, Blocks=44 |

**Recommended: v4** - This forces the exact block positions from the working hacked profile.

## Hardcoded Values (v4)

From analysis of the working hacked profile:
- `TARGET_STARTING_BLOCK = 3` - Avatar must start at block 3
- `TARGET_TOTAL_BLOCKS = 44` - Avatar uses 44 blocks
- `TARGET_FLAGS = 0x20` - FileNameLengthFlags value
- `AVATAR_FILENAME = "000005445D7062A3C1BBDD0584111F7"` - 31 characters

## The Problem We're Solving

The exploit requires the avatar data to be at specific block positions within the profile STFS container. Velocity's normal injection dynamically allocates blocks, which may place the data at different positions than the working exploit requires.

v4 attempts to solve this by:
1. Using Velocity to inject the avatar (handles STFS structure properly)
2. Patching the file entry to point to block 3 with correct flags
3. Rehashing the profile

**Note:** This may still not work because the actual data is at Velocity's chosen location, not block 3. A true fix may require modifying how Velocity allocates blocks or manually moving the data.

## Troubleshooting

### Error 0xC0000135 (DLL not found)
The exe can't find required DLLs. Use `run_inject.bat` or set PATH manually.

### XboxInternals library not found
Ensure `Velocity/XboxInternals/build/XboxInternals-Win/release/libXboxInternals.a` exists.

### g++ not found
Install MinGW-w64 and update `MINGW_PATH` in `build_all.bat`.

## Related Files

- `../build_exploit.py` - Main Python script that builds the modified avatar
- `../debug_tools/` - Contains verification scripts and built executables
- `../hacked_assets/` - Contains working hacked profile for analysis
- `../JOURNEY.md` - Documentation of reverse engineering findings

## Technical Background

The ABadAvatar exploit works via SIZE FIELD MANIPULATION in the STRB header:
- STRB is at offset 0xD000 within the avatar STFS container
- Size field at STRB+0x48 is modified from 0x2BB2 to 0x20CA
- This causes the parser to read beyond intended bounds
- ROP chain at STRB+0x2200 gains code execution
- First gadget: 0x800664B0 (__restgprlr_31)

Target: Dashboard 17559
