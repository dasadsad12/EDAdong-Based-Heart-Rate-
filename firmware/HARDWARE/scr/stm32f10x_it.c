#include "stm32f10x.h"  
#include "main.h"       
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

/*-------------------------------------------------*/
/*函数名：串口2接收中断函数                        */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void USART2_IRQHandler(void)
{
	u8 data;
	if(USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)
	{
		data=(u8)USART_ReceiveData(USART2);
		if(Usart2_RxCounter < USART2_RXBUFF_SIZE-1)
		{
			if(Connect_flag==0)
			{
				if(data!=0)Usart2_RxBuff[Usart2_RxCounter++]=data;
			}
			else
			{
				Usart2_RxBuff[Usart2_RxCounter++]=data;
				if(Usart2_RxCounter==1)TIM4_ENABLE_status=1;
				else TIM_SetCounter(TIM4,0);
			}
		}
	}
}
/*-------------------------------------------------*/
/*函数名：定时器4中断服务函数                      */
/*参  数：无                                       */
/*返回值：无                                       */
/*说  明：用来判断接收的数据包的间隔							 */
/*				接收到一个包之后停顿30ms,如果确实没数据了*/
/*				就把刚才接收到的数据放入接收缓存区中了   */                                   
/*-------------------------------------------------*/
void TIM4_IRQHandler(void)
{
	if(TIM_GetITStatus(TIM4, TIM_IT_Update) != RESET){                //如果TIM_IT_Update置位，表示TIM4溢出中断，进入if	
		if(TIM4_ENABLE_status)
		{
		memcpy(&MQTT_RxDataInPtr[1],Usart2_RxBuff,Usart2_RxCounter);  //拷贝数据到接收缓冲区
		MQTT_RxDataInPtr[0] = Usart2_RxCounter;                       //记录数据长度	
		MQTT_RxDataInPtr+=BUFF_UNIT;                                  //指针下移
		if(MQTT_RxDataInPtr==MQTT_RxDataEndPtr)                       //如果指针到缓冲区尾部了
			MQTT_RxDataInPtr = MQTT_RxDataBuf[0];                     //指针归位到缓冲区开头
		Usart2_RxCounter = 0;                                         //串口2接收数据量变量清零
		ping_count=0;
		TIM4_ENABLE_status=0;
		TIM_SetCounter(TIM4, 0);                        			  //清零定时器4计数器
	  }
		
    if(high_speed_status==1||low_speed_status==1)
		{
			ping_count++;
		}
		else
		{
			ping_count=0;
		}
		if(ping_count>=67&&high_speed_status==1)
		{
			ping_count=0;
		  switch(Ping_flag){                               //判断Ping_flag的状态
		  	case 0:										 //如果Ping_flag等于0，表示正常状态，发送Ping报文  
		  			MQTT_PingREQ(); 					 //添加Ping报文到发送缓冲区  
		  			break;
		  	case 1:										 //如果Ping_flag等于1，说明上一次发送到的ping报文，没有收到服务器回复，所以1没有被清除为0，可能是连接异常，我们要启动快速ping模式
		  			ping_count=0;
		  	    high_speed_status=1;
		  	    low_speed_status=0;
		  			MQTT_PingREQ();  					 //添加Ping报文到发送缓冲区  
		  			break;
		  	case 2:										 //如果Ping_flag等于2，说明还没有收到服务器回复
		  	case 3:				                         //如果Ping_flag等于3，说明还没有收到服务器回复
		  	case 4:				                         //如果Ping_flag等于4，说明还没有收到服务器回复	
		  			MQTT_PingREQ();  					 //添加Ping报文到发送缓冲区 
		  			break;
		  	case 5:										 //如果Ping_flag等于5，说明我们发送了多次ping，均无回复，应该是连接有问题，我们重启连接
		  			Connect_flag = 0;                    //连接状态置0，表示断开，没连上服务器
		  			ping_count=0;
		  	    low_speed_status=0;
		  	    high_speed_status=0;	
		  			break;			
		  }
		  Ping_flag++;           		             		 //Ping_flag自增1，表示又发送了一次ping，期待服务器的回复	
		}
    else if(ping_count==1000&&low_speed_status==1)
    {
			ping_count=0;
		  switch(Ping_flag){                               //判断Ping_flag的状态
		  	case 0:										 //如果Ping_flag等于0，表示正常状态，发送Ping报文  
		  			MQTT_PingREQ(); 					 //添加Ping报文到发送缓冲区  
		  			break;
		  	case 1:										 //如果Ping_flag等于1，说明上一次发送到的ping报文，没有收到服务器回复，所以1没有被清除为0，可能是连接异常，我们要启动快速ping模式
		  			ping_count=0;
		  	    high_speed_status=1;
		  	    low_speed_status=0;
		  			MQTT_PingREQ();  					 //添加Ping报文到发送缓冲区  
		  			break;
		  	case 2:										 //如果Ping_flag等于2，说明还没有收到服务器回复
		  	case 3:				                         //如果Ping_flag等于3，说明还没有收到服务器回复
		  	case 4:				                         //如果Ping_flag等于4，说明还没有收到服务器回复	
		  			MQTT_PingREQ();  					 //添加Ping报文到发送缓冲区 
		  			break;
		  	case 5:										 //如果Ping_flag等于5，说明我们发送了多次ping，均无回复，应该是连接有问题，我们重启连接
		  			Connect_flag = 0;                    //连接状态置0，表示断开，没连上服务器
		  			ping_count=0;
		  	    low_speed_status=0;
		  	    high_speed_status=0;	
		  			break;			
		  }
		  Ping_flag++;           		             		 //Ping_flag自增1，表示又发送了一次ping，期待服务器的回复				
		}			
		TIM_ClearITPendingBit(TIM4, TIM_IT_Update);     			  //清除TIM4溢出中断标志
	}
}
/*-------------------------------------------------*/
/*函数名：定时器3中断服务函数                      */
/*参  数：无                                       */
/*返回值：无                                       */
/*说  明：每30s发送一个Ping包,防止掉线						 */
/*-------------------------------------------------*/
void TIM3_IRQHandler(void)
{

	if(TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET)
  { 

    TIM_ClearITPendingBit(TIM3, TIM_IT_Update);      //清除TIM3溢出中断标志 	
	}
}
/*-------------------------------------------------*/
/*函数名：定时器2中断服务函数                      */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void TIM2_IRQHandler(void)
{
	static u8 i=0;
	if(TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
	{
		i++;
		if(i==3)i=1;
		mqtt_publish_stage=i;
		mqtt_publish_pending=1;
	}
	TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
}
/*-------------------------------------------------*/
/*函数名：不可屏蔽中断处理函数                     */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void NMI_Handler(void)
{

}

/*-------------------------------------------------*/
/*函数名：硬件出错后进入的中断处理函数             */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void HardFault_Handler(void)
{

}

/*-------------------------------------------------*/
/*函数名：内存管理中断处理函数                     */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void MemManage_Handler(void)
{

}

/*-------------------------------------------------*/
/*函数名：预取指失败，存储器访问失败中断处理函数   */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void BusFault_Handler(void)
{

}

/*-------------------------------------------------*/
/*函数名：未定义的指令或非法状态处理函数           */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void UsageFault_Handler(void)
{

}

/*-------------------------------------------------*/
/*函数名：软中断，SWI 指令调用的处理函数           */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void SVC_Handler(void)
{
	
}

/*-------------------------------------------------*/
/*函数名：调试监控器处理函数                       */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void DebugMon_Handler(void)
{
	
}

/*-------------------------------------------------*/
/*函数名：可挂起的系统服务处理函数                 */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void PendSV_Handler(void)
{
}

/*-------------------------------------------------*/
/*函数名：SysTic系统嘀嗒定时器处理函数             */
/*参  数：无                                       */
/*返回值：无                                       */
/*-------------------------------------------------*/
void SysTick_Handler(void)
{
 
}
