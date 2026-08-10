#ifndef __KEY_H
#define __KEY_H	
#include "sys.h"
#define ADD           GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_12)
#define ADD_PRES 	    1	
#define REDUCE        GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_13)
#define REDUCE_PRES 	2	
#define SET           GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_14)
#define SET_PRES 	    3	
#define CHOICE        GPIO_ReadInputDataBit(GPIOB,GPIO_Pin_15)
#define CHOICE_PRES 	4	
void KEY_Init(void);	  
u8 KEY_Scan(u8 mode);  

#endif
