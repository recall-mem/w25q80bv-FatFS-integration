/*-----------------------------------------------------------------------*/
/* Low level disk I/O module SKELETON for FatFs     (C)ChaN, 2025        */
/*-----------------------------------------------------------------------*/
/* If a working storage control module is available, it should be        */
/* attached to the FatFs via a glue function rather than modifying it.   */
/* This is an example of glue functions to attach various exsisting      */
/* storage control modules to the FatFs module with a defined API.       */
/*-----------------------------------------------------------------------*/

#include "ff.h"			/* Basic definitions of FatFs */
#include "diskio.h"		/* Declarations FatFs MAI */

/* Example: Declarations of the platform and disk functions in the project */
#include "stm32f10x.h"                  // Device header
#include "w25q80bv.h"										// Flash memory driver


/* Example: Mapping of physical drive number for each drive */
#define DEV_FLASH	0	/* Map FTL to physical drive 0 */
#define DEV_MMC		1	/* Map MMC/SD card to physical drive 1 */
#define DEV_USB		2	/* Map USB MSD to physical drive 2 */


#define NULL	((void*)0)
#define KBYTE(kb)		((kb) * 1024)
// Helper macro :)
#define PIN(pin)			\
				( (pin>7)			\
				? 4*(pin-8)		\
				: (4*pin) )

static uint8_t mflags = 0;
// bit0 - disk initialized


/*-----------------------------------------------------------------------*/
/* Get Drive Status                                                      */
/*-----------------------------------------------------------------------*/

DSTATUS disk_status (
	BYTE pdrv		/* Physical drive nmuber to identify the drive */
)
{
	if(
		(pdrv != DEV_FLASH)
		|| !(mflags & 1)
	)	
	{
		return STA_NOINIT;
	}
	
	// Check the clocks and spi configuration
	if(	
		!((RCC->APB2ENR & (1u << 0) 		/*AFIO*/)
		&& (RCC->APB2ENR & (1u << 2)		/*IOPA*/)
		&& (RCC->APB2ENR & (1u << 12)		/*SPI1*/)
		&& (SPI1->CR1	& (1 << 6)				/*SPE*/	))
	)	
	{
		return STA_NOINIT;
	}

	
	return 0;	// OK
}



/*-----------------------------------------------------------------------*/
/* Initialize a Drive                                                    */
/*-----------------------------------------------------------------------*/

DSTATUS disk_initialize (
	BYTE pdrv				/* Physical drive nmuber to identify the drive */
)
{
	if(pdrv != DEV_FLASH)	{
		return STA_NOINIT;
	}

	uint32_t id = w25q_read_jedec_id();
	if(id != 0x00EF4014u)	{
		return STA_NOINIT;	// Wrong chip??
	}
	
	mflags |= 1;
	
	
	return 0;	// OK
}



/*-----------------------------------------------------------------------*/
/* Read Sector(s)                                                        */
/*-----------------------------------------------------------------------*/

DRESULT disk_read (
	BYTE pdrv,		/* Physical drive nmuber to identify the drive */
	BYTE *buff,		/* Data buffer to store read data */
	LBA_t sector,	/* Start sector in LBA */
	UINT count		/* Number of sectors to read */
)
{
	if((pdrv != DEV_FLASH)
		|| (sector > 255) 
		|| (count == 0) 
		|| (buff == NULL)
	)	
	{
		return RES_PARERR;
	}
	
	// The reason im using KBYTES because Sector size is 4KB
	// FF_MAX/MIN_SS is (4 * 1024) bytes
	// If read count is more than remaining sectors return RES_PARERR
	if((sector + count) > 256)	{
		return RES_PARERR;
	}
	
	w25q_read(
		(uint32_t)(sector * KBYTE(4)),
		buff,
		KBYTE(count)
	);
	
	
	return RES_OK;
}



/*-----------------------------------------------------------------------*/
/* Write Sector(s)                                                       */
/*-----------------------------------------------------------------------*/

#if FF_FS_READONLY == 0

DRESULT disk_write (
	BYTE pdrv,			/* Physical drive nmuber to identify the drive */
	const BYTE *buff,	/* Data to be written */
	LBA_t sector,		/* Start sector in LBA */
	UINT count			/* Number of sectors to write */
)
{
	if((pdrv != DEV_FLASH)
		|| (sector > 255) 
		|| (count == 0) 
		|| (buff == NULL)
	)	
	{
		return RES_PARERR;
	}
	
	// The reason im using KBYTES because Sector size is 4KB
	// FF_MAX/MIN_SS is (4 * 1024) bytes
	// If write count is more than remaining sectors return RES_PARERR
	if((sector + count) > 256)	{
		return RES_PARERR;
	}
	
	// a page is 256 bytes
	// a sector is 16 page
	uint32_t addr = (uint32_t)(sector * KBYTE(4));
	for(uint16_t n=0; n<count; n++)	{	// for 1
		// Erase sector first
		w25q_sector_erase(
			addr
		);	
		for(uint16_t m=0; m<16; m++)	{	// for 2
			uint8_t ec = w25q_program_page(
				addr,
				(uint8_t*)buff,
				256
			);
			if(ec) {GPIOC->BSRR = (1 << (13+16));}
			buff += 256;
			addr += 256;
		}	// for 2
	}	// for 1
	
	
	return RES_OK;
}

#endif


/*-----------------------------------------------------------------------*/
/* Miscellaneous Functions                                               */
/*-----------------------------------------------------------------------*/

DRESULT disk_ioctl (
	BYTE pdrv,		/* Physical drive nmuber (0..) */
	BYTE cmd,		/* Control code */
	void *buff		/* Buffer to send/receive control data */
)
{
	// NULL check gives error at last line of the f_mkfs function
	if(pdrv != DEV_FLASH)	{
		return RES_PARERR;
	}
	
	switch(cmd)
	{
		case CTRL_SYNC:
			// Make sure the device has finished pending write process.
			while(w25q_read_status_reg() & 1);
			break;
		case GET_SECTOR_COUNT:
			*((uint32_t*)buff) = 256;
			break;
		case GET_SECTOR_SIZE:
			*((uint32_t*)buff) = KBYTE(4);
			break;
		case GET_BLOCK_SIZE:
			*((uint32_t*)buff) = 1;
			break;
		case CTRL_TRIM:
			// Not used -> FF_USE_TRIM		0
			break;
		default:
			break;
	}
	
	return RES_OK;
}





