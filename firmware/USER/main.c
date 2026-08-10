#include "stm32f10x.h"  
#include "main.h"       
#include "delay.h"        
#include "adc.h"
#include "key.h"  
#include "beep.h"
#include "oled.h"
#include "show.h"
#include "mqtt.h"  
#include "wifi.h"	    	
#include "gy906.h"
#include "usart1.h"     
#include "usart2.h"     
#include "timer1.h"     
#include "timer2.h"     
#include "timer3.h"     
#include "timer4.h" 
#include "iic.h"
#include "blood.h"
#include "MAX30102.h"
#include "special_pin.h"

//用来看阿里云发包的参数
u8 low_speed_status=0;     //低速ping
u8 high_speed_status=0;    //高速ping
u16 ping_count=0;          //ping的计数	
u8 TIM4_ENABLE_status=0;
volatile u8 mqtt_service_pending=0;
volatile u8 mqtt_publish_pending=0;
volatile u8 mqtt_publish_stage=0;   //定时器四使能。
//追踪及特殊参数
u8 show_mode=0;            //显示模式
u8 tiaozheng_status;
u8 baojing_status;
u8 baojing_enable=1;
u8 ceshi_status;
u8 heart_shuju;
u8 heart_data_valid=0;            //心率数据
u8 heart_yuzhi=180;        //心率阈值
float msp20_data;
u8 msp20_data_valid=0;          //血压数据
float msp20_yuzhi=20.0f;   //血压数据
float spo2_shuju;
u8 spo2_data_valid=0;          //血氧数据
float spo2_yuzhi=80.00f;   //血氧阈值
float people_temp;
u8 temp_data_valid=0;         //人体温度
float temp_yuzhi=40.00f;   //温度阈值
double jingdu;             //当前经度  
double weidu;              //当前纬度

            
void errorLog(int num);
void parseGpsBuffer(void);
void printGpsBuffer(void);
int hextoDec(int hex)
{
	 int sum=0,mul=1;
	 int i,r;
	 int count=0;
	 do{
	  r=hex%16;
	  for(i=0;i<count;i++)
	   mul*=16;
	  mul*=r;
	  sum+=mul;
	  mul=1;
	  count++; 
	 }while(hex/=16);
	 if(sum==48)sum=0;
	 else if(sum==49)sum=1;
	 else if(sum==50)sum=2;
	 else if(sum==51)sum=3;
	 else if(sum==52)sum=4;
	 else if(sum==53)sum=5;
	 else if(sum==54)sum=6;
	 else if(sum==55)sum=7;
	 else if(sum==56)sum=8;
	 else if(sum==57)sum=9;
	 return sum;
}
void mqtt_connect(void)    //mqtt连接函数
{
	if(Connect_flag==1)
	{     
		if(MQTT_TxDataOutPtr != MQTT_TxDataInPtr)      //if成立的话，说明发送缓冲区有数据了
		{                
			if((MQTT_TxDataOutPtr[1]==0x10)||((MQTT_TxDataOutPtr[1]==0x82)&&(ConnectPack_flag==1))||(SubcribePack_flag==1))
			{    
				MQTT_TxData(MQTT_TxDataOutPtr);            //发送数据
				MQTT_TxDataOutPtr += BUFF_UNIT;            //指针下移
				if(MQTT_TxDataOutPtr==MQTT_TxDataEndPtr)   //如果指针到缓冲区尾部了
					MQTT_TxDataOutPtr = MQTT_TxDataBuf[0];   //指针归位到缓冲区开头
			} 				
		}                                             
		if(MQTT_RxDataOutPtr != MQTT_RxDataInPtr)      //处理发送缓冲区数据的else if分支结尾
		{  													
			if((MQTT_RxDataOutPtr[0]==4)&&(MQTT_RxDataOutPtr[1]==0x20))
			{             			
			    switch(MQTT_RxDataOutPtr[4])
				{					
					case 0x00 : ConnectPack_flag = 1;        //CONNECT报文成功，订阅报文可发
								break;                             //跳出分支case 0x00                                              
					case 0x01 : Connect_flag = 0;            //Connect_flag置零，重启连接
								break;                             //跳出分支case 0x01   
					case 0x02 : Connect_flag = 0;            //Connect_flag置零，重启连接
								break;                             //跳出分支case 0x02 
					case 0x03 : Connect_flag = 0;            //Connect_flag置零，重启连接
								break;                             //跳出分支case 0x03
					case 0x04 : Connect_flag = 0;            //Connect_flag置零，重启连接						
								break;                             //跳出分支case 0x04
					case 0x05 : Connect_flag = 0;            //Connect_flag置零，重启连接						
								break;                             //跳出分支case 0x05 		
					default   : Connect_flag = 0;            //Connect_flag置零，重启连接					
								break;                             //跳出分支case default 								
				}				
			}			
			else if((MQTT_RxDataOutPtr[0]==5)&&(MQTT_RxDataOutPtr[1]==0x90))
			{ 
					switch(MQTT_RxDataOutPtr[5])
				{					
					case 0x00 :
					case 0x01 : SubcribePack_flag = 1;       //SubcribePack_flag置1，表示订阅报文成功，其他报文可发送
											Ping_flag = 0;               //Ping_flag清零
					            ping_count=0;
					            low_speed_status=1;
											high_speed_status=0;
								      break;                       //跳出分支                                             
					default   : Connect_flag = 0;            //Connect_flag置零，重启连接
						          break;                       //跳出分支 								
				}					
			}
			else if((MQTT_RxDataOutPtr[0]==2)&&(MQTT_RxDataOutPtr[1]==0xD0))
			{ 
				if(Ping_flag==1)
				{                                          //如果Ping_flag=1，表示第一次发送
					 Ping_flag = 0;    				               //要清除Ping_flag标志
				}
				else if(Ping_flag>1)                       //如果Ping_flag>1，表示是多次发送了，而且是2s间隔的快速发送
				{ 				  
					Ping_flag = 0;     				               //要清除Ping_flag标志
					ping_count=0;
					low_speed_status=1;
					high_speed_status=0;
				}				
			}	
			else if((MQTT_RxDataOutPtr[1]==0x30))
			{ 
				MQTT_DealPushdata_Qs0(MQTT_RxDataOutPtr);  //处理等级0推送数据
			}									
			MQTT_RxDataOutPtr += BUFF_UNIT;              //指针下移
			if(MQTT_RxDataOutPtr==MQTT_RxDataEndPtr)     //如果指针到缓冲区尾部了
			{
				MQTT_RxDataOutPtr = MQTT_RxDataBuf[0];     //指针归位到缓冲区开头         
			}					
		}		
	}
	else
	{
		TIM4_ENABLE_status=0;
		ping_count=0;
		low_speed_status=0;
		high_speed_status=0;
		WiFi_RxCounter=0;                              //WiFi接收数据量变量清零                        
		memset(WiFi_RX_BUF,0,WiFi_RXBUFF_SIZE);        //清空WiFi接收缓冲区 
		if(WiFi_Connect_IoTServer()==0)                //如果WiFi连接云服务器函数返回0，表示正确，进入if
		{   			     
			Connect_flag = 1;                            //Connect_flag置1，表示连接成功	
			WiFi_RxCounter=0;                            //WiFi接收数据量变量清零                        
			memset(WiFi_RX_BUF,0,WiFi_RXBUFF_SIZE);      //清空WiFi接收缓冲区 
			MQTT_Buff_ReInit();                          //重新初始化发送缓冲区 
			TIM2_ENABLE_1S();			
		}				
	}		
}


void mqtt_publish_service(void)
{
	char temp[256];
	if(mqtt_publish_pending==0 || Connect_flag!=1)return;
	mqtt_publish_pending=0;
	memset(temp,0,256);
	if(mqtt_publish_stage==1)
	{
		sprintf(temp,"{\"params\":{\"heart\":%d,\"spo2\":%0.2f,\"temp\":%0.1f,\"msp\":%0.1f}}",heart_shuju,spo2_shuju,people_temp,msp20_data);
		MQTT_PublishQs0(P_TOPIC_NAME,temp,strlen(temp));
	}
	else if(mqtt_publish_stage==2)
	{
		sprintf(temp,"{\"params\":{\"jing\":%0.2f,\"wei\":%0.2f,\"bao\":%d}}",jingdu,weidu,baojing_status);
		MQTT_PublishQs0(P_TOPIC_NAME,temp,strlen(temp));
	}
}
int main(void) 
{	
  delay_init();                   //延时功能初始化        
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);	 //设置NVIC中断分组2:2位抢占优先级，2位响应优先级	
	SPECIAL_PIN_Init();             //特殊引脚初始化	
  
	USART1_Init(9600);              //GPS定位传感器初始化，波特率9600
	Usart2_Init(115200);            //阿里云串口初始化，波特率115200	
           
	Init_adc();                     //ADC初始化
	KEY_Init();                     //按键初始化
	LED_Init();                     //LED初始化
	BEEP_Init();                    //BEEP初始化
	OLED_Init();			              //初始化OLED  
	OLED_Clear();                   //OLED清屏 
  page_one();                     //显示第一个界面
	
  IIC_GPIO_INIT();		            //MAX30102心率血氧传感器初始化
	MAX30102_GPIO();	        
	Max30102_reset();	        
	MAX30102_Config();  	
	
	Mlx96014_Configuration();       //红外测温初始化	

	WiFi_ResetIO_Init();            //初始化WiFi的复位IO
  MQTT_Buff_Init();               //初始化接收,发送,命令数据的 缓冲区 以及各状态参数
	AliIoT_Parameter_Init();	      //初始化连接OneNet云IoT平台MQTT服务器的参数	
  
  TIM1_Time_Init(99,7199);        //TIM1初始化，定时时间 100*7200*1000/72000000 = 10ms
	TIM4_Init(300,7200);            //TIM4初始化，定时时间 300*7200*1000/72000000 = 30ms
	while(1)                        //主循环
	{
		if(mqtt_service_pending)
		{
			mqtt_service_pending=0;
			mqtt_connect();
		}
		if(mqtt_publish_pending)
		{
			mqtt_publish_service();
		}
		 blood_Loop();
    parseGpsBuffer();                         //获取经纬度数据
		printGpsBuffer();		                      //发送经纬度数据	
		if(Save_Data.longitude[5]=='.')           //这是用来判断精度的整数位为100以内还是100以外，好专门解析出数据
		{
		  jingdu=hextoDec(Save_Data.longitude[0])*100+hextoDec(Save_Data.longitude[1])*10+hextoDec(Save_Data.longitude[2])+(double)(hextoDec(Save_Data.longitude[3])*10+hextoDec(Save_Data.longitude[4])+(float)(hextoDec(Save_Data.longitude[6]))/10+(float)(hextoDec(Save_Data.longitude[7]))/100)/60;
		}
		else if(Save_Data.longitude[4]=='.')
		{
			jingdu=hextoDec(Save_Data.longitude[0])*10+hextoDec(Save_Data.longitude[1])+(double)(hextoDec(Save_Data.longitude[2])*10+hextoDec(Save_Data.longitude[3])+(float)(hextoDec(Save_Data.longitude[5]))/10+(float)(hextoDec(Save_Data.longitude[6]))/100)/60;
		}
		if(Save_Data.latitude[5]=='.')            //同理，这是用来解析维度数据
		{
		  weidu=hextoDec(Save_Data.latitude[0])*100+hextoDec(Save_Data.latitude[1])*10+hextoDec(Save_Data.latitude[2])+(double)(hextoDec(Save_Data.latitude[3])*10+hextoDec(Save_Data.latitude[4])+(float)(hextoDec(Save_Data.latitude[6]))/10+(float)(hextoDec(Save_Data.latitude[7]))/100)/60;
		}
		else if(Save_Data.latitude[4]=='.')
		{                                                                                                                                                                                                                                                                                                           
			weidu=hextoDec(Save_Data.latitude[0])*10+hextoDec(Save_Data.latitude[1])+(double)(hextoDec(Save_Data.latitude[2])*10+hextoDec(Save_Data.latitude[3])+(float)(hextoDec(Save_Data.latitude[5]))/10+(float)(hextoDec(Save_Data.latitude[6]))/100)/60;
		}	
		if(show_mode==1)
		{
        OLED_ShowNum(72,0,(u8)jingdu,3,16);                //显示经度整数位数据
        OLED_ShowNum(104,0,(u16)(jingdu*100)%100,2,16);		 //显示经度小数位数据
        OLED_ShowNum(72,2,(u8)weidu,3,16);                 //显示维度整数位数据
        OLED_ShowNum(104,2,(u16)(weidu*100)%100,2,16);	   //显示维度小数位数据
	  }	 
		Delay_Ms(10);
	}
}
void errorLog(int num)
{
	if (1)
	{
	  printf("ERROR%d\r\n",num);
	}
}

void parseGpsBuffer()
{
	char *subString;
	char *subStringNext;
	char i = 0;
	if (Save_Data.isGetData)
	{
		Save_Data.isGetData = false;
		printf("**************\r\n");
		printf(Save_Data.GPS_Buffer);

		
		for (i = 0 ; i <= 6 ; i++)
		{
			if (i == 0)
			{
				if ((subString = strstr(Save_Data.GPS_Buffer, ",")) == NULL)
					errorLog(1);	//解析错误
			}
			else
			{
				subString++;
				if ((subStringNext = strstr(subString, ",")) != NULL)
				{
					char usefullBuffer[2]; 
					switch(i)
					{
						case 1:memcpy(Save_Data.UTCTime, subString, subStringNext - subString);break;	//获取UTC时间
						case 2:memcpy(usefullBuffer, subString, subStringNext - subString);break;	//获取UTC时间
						case 3:memcpy(Save_Data.latitude, subString, subStringNext - subString);break;	//获取纬度信息
						case 4:memcpy(Save_Data.N_S, subString, subStringNext - subString);break;	//获取N/S
						case 5:memcpy(Save_Data.longitude, subString, subStringNext - subString);break;	//获取经度信息
						case 6:memcpy(Save_Data.E_W, subString, subStringNext - subString);break;	//获取E/W

						default:break;
					}

					subString = subStringNext;
					Save_Data.isParseData = true;
					if(usefullBuffer[0] == 'A')
						Save_Data.isUsefull = true;
					else if(usefullBuffer[0] == 'V')
						Save_Data.isUsefull = false;

				}
				else
				{
					errorLog(2);	//解析错误
				}
			}


		}
	}
}

void printGpsBuffer()
{
	if (Save_Data.isParseData)
	{
		Save_Data.isParseData = false;
		
		printf("Save_Data.UTCTime = ");
		printf(Save_Data.UTCTime);
		printf("\r\n");

		if(Save_Data.isUsefull)
		{
			Save_Data.isUsefull = false;
			printf("Save_Data.latitude = ");
			printf(Save_Data.latitude);
			printf("\r\n");


			printf("Save_Data.N_S = ");
			printf(Save_Data.N_S);
			printf("\r\n");

			printf("Save_Data.longitude = ");
			printf(Save_Data.longitude);
			printf("\r\n");

			printf("Save_Data.E_W = ");
			printf(Save_Data.E_W);
			printf("\r\n");
		}
		else
		{
			printf("GPS DATA is not usefull!\r\n");
		}		
	}
}


