#include "show.h"
#include "sys.h"
#include "delay.h"
#include "oled.h"
void page_one(void)
{
	OLED_Clear();
	OLED_ShowCHinese(0,0,0);OLED_ShowCHinese(16,0,1);OLED_ShowCHinese(32,0,2);OLED_ShowCHinese(48,0,3);//当前心率	
	OLED_ShowCHinese(0,2,0);OLED_ShowCHinese(16,2,1);OLED_ShowCHinese(32,2,4);OLED_ShowCHinese(48,2,5);//当前血氧
	OLED_ShowCHinese(0,4,0);OLED_ShowCHinese(16,4,1);OLED_ShowCHinese(32,4,6);OLED_ShowCHinese(48,4,7);//当前体温
	OLED_ShowCHinese(0,6,0);OLED_ShowCHinese(16,6,1);OLED_ShowCHinese(32,6,8);OLED_ShowCHinese(48,6,9);//当前血压	
	OLED_ShowString(64,0,":  000  ",16);
	OLED_ShowString(64,2,":000.00%",16);
	OLED_ShowString(64,4,":000.0*C",16);
	OLED_ShowString(64,6,":00.0kPa",16);
}
void page_two(void)
{
	OLED_Clear();
  OLED_ShowCHinese(0,0,0);OLED_ShowCHinese(0+16,0,1);OLED_ShowCHinese(0+32,0,10);OLED_ShowCHinese(0+48,0,12);
  OLED_ShowCHinese(0,2,0);OLED_ShowCHinese(0+16,2,1);OLED_ShowCHinese(0+32,2,11);OLED_ShowCHinese(0+48,2,12);
	OLED_ShowCHinese(0,4,13);OLED_ShowCHinese(0+16,4,14);OLED_ShowCHinese(0+32,4,15);OLED_ShowCHinese(0+48,4,16);
  OLED_ShowString(64,0,":   .   ",16);	
	OLED_ShowString(64,2,":   .   ",16);	
	OLED_ShowString(64,4,":       ",16);
}
void page_three(void)
{
	OLED_Clear();
  OLED_ShowCHinese(32,0,0);OLED_ShowCHinese(32+16,0,1);OLED_ShowCHinese(32+32,0,21);OLED_ShowCHinese(32+48,0,22);
  OLED_ShowString(52,4,"000",16);	
}
void page_four(void)
{
	OLED_Clear();
  OLED_ShowCHinese(32,0,4);OLED_ShowCHinese(32+16,0,5);OLED_ShowCHinese(32+32,0,21);OLED_ShowCHinese(32+48,0,22);
  OLED_ShowString(44,4,"00.00",16);	
}
void page_five(void)
{
	OLED_Clear();
  OLED_ShowCHinese(32,0,6);OLED_ShowCHinese(32+16,0,7);OLED_ShowCHinese(32+32,0,21);OLED_ShowCHinese(32+48,0,22);
  OLED_ShowString(36,4,"000.0*C",16);	
}
void page_six(void)
{
	OLED_Clear();
  OLED_ShowCHinese(32,0,8);OLED_ShowCHinese(32+16,0,9);OLED_ShowCHinese(32+32,0,21);OLED_ShowCHinese(32+48,0,22);
  OLED_ShowString(36,4,"00.0kPa",16);	
}