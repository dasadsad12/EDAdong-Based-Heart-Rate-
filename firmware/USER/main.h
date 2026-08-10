/*-----------------------------------------------------*/
/*              超纬电子STM32系列开发板                */
/*-----------------------------------------------------*/
/*                     程序结构                        */
/*-----------------------------------------------------*/
/*USER     ：包含程序的main函数，是整个程序的入口      */
/*HARDWARE ：包含开发板各种功能外设的驱动程序          */
/*CORE     ：包含STM32的核心程序，官方提供，我们不修改 */
/*STLIB    ：官方提供的库文件，我们不修改              */
/*-----------------------------------------------------*/
/*                                                     */
/*           程序main函数，入口函数头文件              */
/*                                                     */
/*-----------------------------------------------------*/

#ifndef __MAIN_H
#define __MAIN_H
 
extern u8 low_speed_status;     //低速ping
extern u8 high_speed_status;    //高速ping
extern u16 ping_count;          //ping的计数	
extern u8 TIM4_ENABLE_status;
extern volatile u8 mqtt_service_pending;
extern volatile u8 mqtt_publish_pending;
extern volatile u8 mqtt_publish_stage;   //定时器四使能。
extern u8 ceshi_status;
extern u8 show_mode;            //显示模式
extern u8 tiaozheng_status;
extern u8 baojing_status;
extern u8 baojing_enable;
extern u8 heart_yuzhi;        //心率阈值
extern float msp20_yuzhi;   //血压数据
extern float spo2_yuzhi;   //血氧阈值
extern float temp_yuzhi;   //温度阈值 
extern u8 heart_shuju;
extern u8 heart_data_valid;            //心率数据
extern float msp20_data;
extern u8 msp20_data_valid;            //血压数据
extern float spo2_shuju;
extern u8 spo2_data_valid;          //血氧数据
extern float people_temp;
extern u8 temp_data_valid;         //人体温度
extern double jingdu;             //当前经度  
extern double weidu;              //当前纬度
extern void mqtt_connect(void);
#endif











