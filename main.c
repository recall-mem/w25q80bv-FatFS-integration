#include "main.h"
#include "diskio.h"


FATFS fs;
BYTE work[4096];  // FF_MAX_SS = 4096
uint8_t buffer[2048];
MKFS_PARM opt = {
	.fmt			= FM_FAT | FM_SFD,
	.n_fat		= 1,
	.align		= 1,
	.n_root		= 512,
	.au_size	= 4096
};
SPI_CONFIG spi_conf = {
		.baudrate	= SPI_BRDIV2,
		.bitorder	= SPI_MSB_FIRST,
		.mode			= SPI_MODE0
};


int main()
{
	init_clocks();
	init_pins();
	systick_init();
	spi1_init(&spi_conf);
	
	const char* path = "0:";
	const char* filepath = "0:test.txt";
	FRESULT res = 0;
	
	
	
	// breakpoint
	res = f_mount(&fs, path, 1);
	
	FIL file;
	UINT bw;
	
	// breakpoint
	res = f_open(&file, filepath, FA_CREATE_ALWAYS | FA_WRITE);
	
	if(res == FR_OK)	{
		f_write(&file, "Hello Flash!", 12, &bw);
		f_close(&file);
	}	
	
	uint8_t buff[64];
	uint32_t br=0;
	
	// breakpoint
	res = f_open(&file, filepath, FA_READ);
	
	if(res == FR_OK)	{
		f_read(&file, buff, sizeof(buff), &br);
		f_close(&file);
	}	
	
	
	while(1){}
		
	
	return 0;
}


void init_clocks()
{
	RCC->APB2ENR |= (1u << 0);		//AFIO clock enable
	RCC->APB2ENR |= (1u << 2);		//IOPA clock enable
	RCC->APB2ENR |= (1 << 4); //enable IOPC clock
	RCC->APB2ENR |= (1u << 12);		//SPI1 clock enable
}


void init_pins()
{
	// INIT SPI1 PINS
	// PA4 = CS, PA5 = SCK, PA6 = MISO, PA7 = MOSI
	GPIOA->CRL &= ~(0xF << PIN(4));
	GPIOA->CRL |= (0b0010 << PIN(4));
	
	GPIOA->CRL &= ~(0xF << PIN(5));
	GPIOA->CRL |= (0b1011 << PIN(5));
	
	GPIOA->CRL &= ~(0xF << PIN(6));
	GPIOA->CRL |= (0b0100 << PIN(6));
	
	GPIOA->CRL &= ~(0xF << PIN(7));
	GPIOA->CRL |= (0b1011 << PIN(7));
	
	// INIT ONBOARD LED PINS
	//PC13 as output for integrated pin 
	GPIOC->CRH &= ~(0xF << 4*5);
	GPIOC->CRH |= (0b0011 << 4*5);
	GPIOC->BSRR = (1 << 13); //led off
}


void blink_led(uint8_t blinks)
{
	for(;blinks>0;blinks--) {
		GPIOC->BSRR = (1 << (13+16));
		for(volatile uint32_t t = 0; t<700000; t++);
		GPIOC->BSRR = (1 << 13);
		for(volatile uint32_t t = 0; t<700000; t++);
	}
}


inline void led_on()
{
	GPIOC->BSRR = (1 << (13+16));	// ILED on
}


inline void led_off()
{
	GPIOC->BSRR = (1 << 13);	// ILED off
}
	