#ifndef __BEEP_H
#define __BEEP_H	 
#include "sys.h"
#define beep PAout(15)// PA12
#define led PAout(12)// PA12
void BEEP_Init(void);//初始化
void LED_Init(void);//初始化
		 				    
#endif
