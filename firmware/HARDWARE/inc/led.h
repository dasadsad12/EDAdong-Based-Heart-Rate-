#ifndef __LED_H
#define __LED_H

#define LED_OFF       GPIO_ResetBits(GPIOA, GPIO_Pin_1)        
#define LED_ON        GPIO_SetBits(GPIOA, GPIO_Pin_1)                   

void LED_Init(void);               //≥ı ºªØ	

#endif
