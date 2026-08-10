#include "stm32f10x.h"  
#include "main.h"     
#include "math.h"
#include "delay.h"      
#include "usart1.h"     
#include "usart2.h"     
#include "timer1.h"     
#include "timer2.h"     
#include "timer3.h"     
#include "timer4.h"     
#include "wifi.h"	    	
#include "beep.h"
#include "mqtt.h"       
#include "key.h"        
#include "oled.h"
#include "show.h"
#include "adc.h"
#include "gy906.h"
#include "special_pin.h"

#define ALARM_CONFIRM_TICKS 300
#define ALARM_RELEASE_TICKS 200

void TIM1_Time_Init(u16 arr,u16 psc)
{
		//TIM1_Init(4999,7199);
	  //计数频率=Tclk/7200=72000000/7200=10000Hz  计一个数用时1/10000s  计数5000次=5000/10000s=500ms
	  //Tout(溢出时间)=(arr+1)*(psc+1)/Tclk =5000*7200/72000000s=500ms
		TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
		NVIC_InitTypeDef NVIC_InitStructure;

		RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE); 
		
		TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);//设置缺省值,这一步最好加上
		TIM_TimeBaseStructure.TIM_Period = arr; //自动重装载寄存器周期的值，溢出值	
		TIM_TimeBaseStructure.TIM_Prescaler =psc; //时钟频率预分频值
		TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; //设置时钟分割:输入捕获模式用来滤波
		TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  //TIM向上计数模式
	    TIM_TimeBaseStructure.TIM_RepetitionCounter=0;//设置重复溢出次数，就是多少次溢出后进入中断，一般为0，只有高级定时器才有用
		TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStructure); 

		TIM_ITConfig(TIM1,TIM_IT_Update,ENABLE ); //允许更新中断

		NVIC_InitStructure.NVIC_IRQChannel = TIM1_UP_IRQn; 
		NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;  
		NVIC_InitStructure.NVIC_IRQChannelSubPriority = 2;  
		NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE; 
		NVIC_Init(&NVIC_InitStructure);  

		TIM_Cmd(TIM1, ENABLE);  
}
float ADC_ConvertedValueLocal; 

void TIM1_UP_IRQHandler(void)   
{
	u8 key;
	static u8 count=0;         //显示计数
	static u8 KEY_count=0;      //按键触发计数
	static u8 GPY96_count=0;    //温度采集模块计数
  static u8 ADC_count=0;      //电压采集模块计数
	static u8 MESSAGE_count=0;  //普通的数据采集计数
	static u8 ALI_count=0;      //阿里云上传计数
	static u16 choice_hold_count=0;
	static u8 choice_hold_latched=0;
	static u16 alarm_abnormal_count=0;
	static u16 alarm_normal_count=0;
	
	static float temp_zong=0.0f;//检测出的人体温度
	static float msp_zong=0.0f; //血压参数		
	if (TIM_GetITStatus(TIM1, TIM_IT_Update) != RESET)  //检查更新中断发生与否
	{
		//计数值自加
		GPY96_count++;  
		KEY_count++;
		MESSAGE_count++;
		ALI_count++;		
		ADC_count++;
		count++;
		if((show_mode==0 || show_mode==1) && CHOICE==0)
		{
			if(choice_hold_count<ALARM_CONFIRM_TICKS)choice_hold_count++;
			if(choice_hold_count>=200 && choice_hold_latched==0)
			{
				baojing_enable=!baojing_enable;
				choice_hold_latched=1;
			}
		}
		else
		{
			choice_hold_count=0;
			choice_hold_latched=0;
		}    //阿里云连接
		if(ALI_count>40)
		{
			mqtt_service_pending=1;
			ALI_count=0;
		}
		//改变显示界面，50ms进行一次计算
		if(KEY_count>=5)
		{
			KEY_count=0;
      key=KEY_Scan(0);
      if(key==SET_PRES)//改变显示界面
		  {
				OLED_Clear();
				beep=0;

			  show_mode+=1;
			  if(show_mode>=6)show_mode=0;
			  if(show_mode==0)page_one();
			  else if(show_mode==1)page_two();
			  else if(show_mode==2)page_three();
			  else if(show_mode==3)page_four();
			  else if(show_mode==4)page_five();
			  else if(show_mode==5)page_six();
		  }
      else if(key==CHOICE_PRES)
		  {
				if(show_mode!=0)tiaozheng_status=!tiaozheng_status;
				else ceshi_status=!ceshi_status;
		  }	
      else if(key==ADD_PRES)
		  {
				if(show_mode==2)
				{
					if(tiaozheng_status==0)heart_yuzhi+=1;
					else heart_yuzhi+=10;
				}
				else if(show_mode==3)
				{
					if(tiaozheng_status==0)spo2_yuzhi+=0.1;
					else spo2_yuzhi+=1;					
				}
				else if(show_mode==4)
				{
					if(tiaozheng_status==0)temp_yuzhi+=0.1;
					else temp_yuzhi+=1;					
				}
				else if(show_mode==5)
				{
					if(tiaozheng_status==0)msp20_yuzhi+=0.1;
					else msp20_yuzhi+=1;					
				}
		  }	
      else if(key==REDUCE_PRES)
		  {
				if(show_mode==2)
				{
					if(tiaozheng_status==0)heart_yuzhi-=1;
					else heart_yuzhi-=10;
				}
				else if(show_mode==3)
				{
					if(tiaozheng_status==0)spo2_yuzhi-=0.1;
					else spo2_yuzhi-=1;					
				}
				else if(show_mode==4)
				{
					if(tiaozheng_status==0)temp_yuzhi-=0.1;
					else temp_yuzhi-=1;					
				}
				else if(show_mode==5)
				{
					if(tiaozheng_status==0)msp20_yuzhi-=0.1;
					else msp20_yuzhi-=1;					
				}
		  }	
	  }		
		//人体体温数据采集，500ms进行一次计算
		temp_zong+=SMBus_ReadTemp();                            	
		if(GPY96_count>=50)
		{
			people_temp = temp_zong/50;
      temp_data_valid=1;
      temp_zong=0;
      GPY96_count=0;				
		}		
		//msp血压数据，每进入一次执行一次运算函数
		ADC_ConvertedValueLocal=(float)ADC_ConvertedValue[0]/4096*3.3f;
		msp_zong+=ADC_ConvertedValueLocal;
		if(ADC_count>=50)       
		{
			ADC_count=0;
			msp20_data=(float)(msp_zong/165*100);
			 msp20_data_valid=1;
			msp_zong=0;
		}		{
                u8 alarm_fast_condition=0;
                u8 alarm_stable_condition=0;
                alarm_fast_condition=((temp_data_valid && people_temp>temp_yuzhi)||
                    (msp20_data_valid && msp20_data>msp20_yuzhi));
                alarm_stable_condition=((ceshi_status && heart_data_valid && heart_shuju>heart_yuzhi)||
                    (spo2_data_valid && spo2_shuju<spo2_yuzhi));
                if(!baojing_enable)
                {
                    alarm_abnormal_count=0;
                    alarm_normal_count=0;
                    baojing_status=0;
                }
                else if(alarm_fast_condition)
                {
                    alarm_abnormal_count=0;
                    alarm_normal_count=0;
                    baojing_status=1;
                }
                else if(alarm_stable_condition)
                {
                    alarm_normal_count=0;
                    if(alarm_abnormal_count<ALARM_CONFIRM_TICKS)
                        alarm_abnormal_count++;
                    if(alarm_abnormal_count>=ALARM_CONFIRM_TICKS)
                        baojing_status=1;
                }
                else
                {
                    alarm_abnormal_count=0;
                    if(baojing_status)
                    {
                        if(alarm_normal_count<ALARM_RELEASE_TICKS)
                            alarm_normal_count++;
                        if(alarm_normal_count>=ALARM_RELEASE_TICKS)
                            baojing_status=0;
                    }
                    else
                    {
                        alarm_normal_count=0;
                        baojing_status=0;
                    }
                }
                }
if(baojing_status)beep=1,led=1;
		else beep=0,led=0;


		//测量函数并显示
    if(MESSAGE_count>=50)
		{		
	  	if(show_mode==0)
	  	{
			  OLED_ShowNum(88,0,heart_shuju,3,16);
			  OLED_ShowNum(72,2,spo2_shuju,3,16);
				OLED_ShowNum(104,2,(u32)(spo2_shuju*100)%100,2,16);
		    OLED_ShowNum(72,4,people_temp,3,16);
		    OLED_ShowNum(104,4,(int)(people_temp*10)%10,1,16);
		    OLED_ShowNum(72,6,msp20_data,2,16);
		    OLED_ShowNum(96,6,(int)(msp20_data*10)%10,1,16);
	  	}
		  else if(show_mode==1)
		  {	
				if(baojing_enable)
				{
					OLED_ShowCHinese(84,4,17);OLED_ShowCHinese(100,4,18);						
				}
				else
				{
					OLED_ShowCHinese(84,4,19);OLED_ShowCHinese(100,4,20);							
				}
       
		  }
      else if(show_mode==2)
			{
        OLED_ShowNum(52,4,heart_yuzhi,3,16);
			}	
      else if(show_mode==3)
			{
			  OLED_ShowNum(44,4,spo2_yuzhi,2,16);
				OLED_ShowNum(68,4,(u32)(spo2_yuzhi*100)%100,2,16);
			}	
      else if(show_mode==4)
			{
		    OLED_ShowNum(36,4,temp_yuzhi,3,16);
		    OLED_ShowNum(68,4,(int)(temp_yuzhi*10)%10,1,16);
			}	
      else if(show_mode==5)
			{
		    OLED_ShowNum(36,4,msp20_yuzhi,2,16);
		    OLED_ShowNum(60,4,(int)(msp20_yuzhi*10)%10,1,16);
			}					
      MESSAGE_count=0;			
		}			
		TIM_ClearITPendingBit(TIM1, TIM_IT_Update);  //清除TIMx更新中断标志 
	}
}

