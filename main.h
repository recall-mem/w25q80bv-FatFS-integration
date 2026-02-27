#ifndef MAIN_H
#define MAIN_H


#include "stm32f10x.h"                  // Device header
#include "SysTick.h"
#include "spi.h"
#include "w25q80bv.h"
#include "ff.h"
#include <stdint.h>
#include <stdlib.h>


#define PIN(pin)			\
				( (pin>7)			\
				? 4*(pin-8)		\
				: (4*pin) )

	
void init_clocks();
void init_pins();

void init_led_pin();
void blink_led(uint8_t blinks);
void led_on();
void led_off();


#endif