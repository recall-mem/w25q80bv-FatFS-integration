# W25Q80BV FatFS Integration

A bare-metal **FatFS integration** for the **Winbond W25Q80BV** 8Mbit serial flash memory on **STM32F103CB** (Blue Pill). Implements the FatFS disk I/O layer (`diskio.c`) without HAL dependencies, enabling a full FAT filesystem on SPI flash.

---

## Overview

This project bridges the [W25Q80BV flash driver](https://github.com/recall-mem/w25q80bv-flash-memory-driver) with [ChaN's FatFS](https://elm-chan.org/fsw/ff/) library by implementing the required `diskio.c` interface.

```
[ Application ]
    f_open / f_read / f_write
         ↓
[ FatFS Core - ff.c ]
         ↓
[ diskio.c - This project ]
         ↓
[ W25Q80BV Driver ]
         ↓
[ SPI1 Hardware ]
```

---

## Hardware

### Pin Connections (SPI1)

| W25Q80BV Pin | STM32F103C8 Pin | Function        |
|--------------|-----------------|-----------------|
| /CS          | PA4             | Chip Select     |
| CLK          | PA5             | SPI Clock       |
| DO (MISO)    | PA6             | Master In       |
| DI (MOSI)    | PA7             | Master Out      |
| /WP          | 3.3V            | Write Protect   |
| /HOLD        | 3.3V            | Hold            |
| VCC          | 3.3V            | Power           |
| GND          | GND             | Ground          |

> **Important:** `/WP` and `/HOLD` pins must be pulled HIGH to 3.3V. Leaving them floating causes unpredictable behavior.

---

## FatFS Configuration (ffconf.h)

Key settings used in this project:

```c
#define FF_MIN_SS    4096   // Minimum sector size
#define FF_MAX_SS    4096   // Maximum sector size (matches flash erase size)
#define FF_USE_MKFS  1      // Enable f_mkfs
#define FF_VOLUMES   1      // Single drive
#define FF_FS_TINY   1      // Minimal RAM usage
```

Setting `FF_MIN_SS` and `FF_MAX_SS` to 4096 aligns FatFS sectors with the flash erase block size, avoiding the read-modify-write overhead that would be required with 512-byte sectors.

---

## diskio.c Implementation

### Sector Mapping

```
Flash address = sector number × 4096
```

| Flash Property | Value  |
|----------------|--------|
| Total size     | 1 MB   |
| Sector size    | 4 KB   |
| Total sectors  | 256    |
| Page size      | 256 B  |
| Pages/sector   | 16     |

### Write Sequence

Each sector write follows the required flash sequence:

```
1. Sector Erase (4KB) → all bytes = 0xFF
2. 16 × Page Program (256B each) → write data
```

### Implemented Commands (disk_ioctl)

| Command          | Returns              |
|------------------|----------------------|
| CTRL_SYNC        | Waits for BSY=0      |
| GET_SECTOR_COUNT | 256                  |
| GET_SECTOR_SIZE  | 4096                 |
| GET_BLOCK_SIZE   | 1                    |
| CTRL_TRIM        | Not used             |

---

## Usage

### First Time (Format)

```c
FATFS fs;
BYTE work[4096];

MKFS_PARM opt = {
    .fmt     = FM_FAT | FM_SFD,  // FAT, no partition table
    .n_fat   = 1,
    .align   = 1,
    .n_root  = 512,
    .au_size = 4096
};

f_mkfs("0:", &opt, work, sizeof(work));
f_mount(&fs, "0:", 1);
```

> `FM_SFD` (Super Floppy Drive) disables partition table generation. Boot sector starts at sector 0.

### Normal Boot

```c
FATFS fs;
res = f_mount(&fs, "0:", 1);
if(res == FR_NO_FILESYSTEM) {
    f_mkfs("0:", &opt, work, sizeof(work));
    f_mount(&fs, "0:", 1);
}
```

### Write a File

```c
FIL file;
UINT bw;

f_open(&file, "0:data.txt", FA_CREATE_ALWAYS | FA_WRITE);
f_write(&file, "Hello Flash!", 12, &bw);
f_close(&file);
```

### Read a File

```c
FIL file;
UINT br;
uint8_t buff[64];

f_open(&file, "0:data.txt", FA_READ);
f_read(&file, buff, sizeof(buff), &br);
f_close(&file);
```

---

## File Structure

```
├── ff.c / ff.h               # FatFS core (unmodified, ChaN)
├── ffconf.h                  # FatFS configuration
├── diskio.c / diskio.h       # Disk I/O layer (this project)
├── spi.h / spi.c             # SPI1 driver (register-level)
├── w25q80bv.h / w25q80bv.c  # W25Q80BV flash driver
├── w25q80bv_instructions.h   # Flash command definitions
├── SysTick.h / SysTick.c    # Microsecond delay
├── main.h / main.c           # Example usage
```

---

## Dependencies

| Dependency | Source |
|------------|--------|
| FatFS R0.15 | [elm-chan.org](https://elm-chan.org/fsw/ff/) |
| W25Q80BV Driver | [w25q80bv-flash-memory-driver](https://github.com/recall-mem/w25q80bv-flash-memory-driver) |

---

## Device Info

| Property       | Value              |
|----------------|--------------------|
| MCU            | STM32F103CB        |
| Flash          | Winbond W25Q80BV   |
| Capacity       | 8 Mbit (1 MB)      |
| Filesystem     | FAT16              |
| Sector Size    | 4 KB               |
| SPI Mode       | Mode 0 (CPOL=0, CPHA=0) |
| FatFS Version  | R0.15              |
