#include "blood.h"
#include "delay.h"
#include "main.h"
uint16_t g_fft_index = 0;         	 	//fft输入输出下标

struct compx s1[FFT_N+16];           	//FFT输入和输出：从S[1]开始存放，根据大小自己定义
struct compx s2[FFT_N+16];           	//FFT输入和输出：从S[1]开始存放，根据大小自己定义

struct
{
	float 	Hp	;			//血红蛋白	
	float 	HpO2;			//氧合血红蛋白
	
}g_BloodWave;//血液波形数据

BloodData g_blooddata = {0};
static u8 blood_signal_present=0;					//血液数据存储

#define CORRECTED_VALUE			47   			//标定血液氧气含量

/*funcation start ------------------------------------------------------------*/
//血液检测信息更新
void blood_data_update(void)
{
	uint16_t ir_valid_count=0;
	uint16_t red_valid_count=0;

	g_fft_index=0;
	while(g_fft_index < FFT_N)
	{
		while(MAX30102_INTPin_Read()==0)
		{
			max30102_read_fifo();
			if(g_fft_index < FFT_N)
			{
				s1[g_fft_index].real = fifo_red;
				s1[g_fft_index].imag= 0;
				s2[g_fft_index].real = fifo_ir;
				s2[g_fft_index].imag= 0;
				if(fifo_ir>10000)ir_valid_count++;
				if(fifo_red>10000)red_valid_count++;
				g_fft_index++;
			}
		}
	}
	blood_signal_present=(ir_valid_count >= (FFT_N*3/4) &&
		red_valid_count >= (FFT_N*3/4));
}
//血液信息转换
void blood_data_translate(void)
{	
	float n_denom;
	uint16_t i;
	int s1_max_index;
	float Heart_Rate;
	float R;
	float sp02_num;

	//直流滤波
	float dc_red =0; 
	float dc_ir =0;
	float ac_red =0; 
	float ac_ir =0;
	
	for (i=0 ; i<FFT_N ; i++ ) 
	{
		dc_red += s1[i].real ;
		dc_ir +=  s2[i].real ;
	}
		dc_red =dc_red/FFT_N ;
		dc_ir =dc_ir/FFT_N ;
	for (i=0 ; i<FFT_N ; i++ )  
	{
		s1[i].real =  s1[i].real - dc_red ; 
		s2[i].real =  s2[i].real - dc_ir ; 
	}
	
	//移动平均滤波
//	printf("***********8 pt Moving Average red******************************************************\r\n");
	for(i = 1;i < FFT_N-1;i++) 
	{
			n_denom= ( s1[i-1].real + 2*s1[i].real + s1[i+1].real);
			s1[i].real=  n_denom/4.00; 
			
			n_denom= ( s2[i-1].real + 2*s2[i].real + s2[i+1].real);
			s2[i].real=  n_denom/4.00; 			
	}
	//八点平均滤波
	for(i = 0;i < FFT_N-8;i++) 
	{
			n_denom= ( s1[i].real+s1[i+1].real+ s1[i+2].real+ s1[i+3].real+ s1[i+4].real+ s1[i+5].real+ s1[i+6].real+ s1[i+7].real);
			s1[i].real=  n_denom/8.00; 
			
			n_denom= ( s2[i].real+s2[i+1].real+ s2[i+2].real+ s2[i+3].real+ s2[i+4].real+ s2[i+5].real+ s2[i+6].real+ s2[i+7].real);
			s2[i].real=  n_denom/8.00; 
		
//			printf("%f\r\n",s1[i].real);		
	}
//	printf("************8 pt Moving Average ir*************************************************************\r\n");
	for(i = 0;i < FFT_N;i++) 
	{
//		printf("%f\r\n",s2[i].real);	
	}
//	printf("**************************************************************************************************\r\n");
	//开始变换显示	
	g_fft_index = 0;	
	//快速傅里叶变换
	FFT(s1);
	FFT(s2);
	
	//解平方
//	printf("开始FFT算法****************************************************************************************************\r\n");
	for(i = 0;i < FFT_N;i++) 
	{
		s1[i].real=sqrtf(s1[i].real*s1[i].real+s1[i].imag*s1[i].imag);
		s1[i].real=sqrtf(s2[i].real*s2[i].real+s2[i].imag*s2[i].imag);
	}
	//计算交流分量
	for (i=1 ; i<FFT_N ; i++ ) 
	{
		ac_red += s1[i].real ;
		ac_ir +=  s2[i].real ;
	}
	
	for(i = 0;i < FFT_N/2;i++) 
	{
//		printf("%f\r\n",s1[i].real);
	}
//	printf("****************************************************************************************\r\n");
	for(i = 0;i < FFT_N/2;i++) 
	{
//		printf("%f\r\n",s2[i].real);
	}
//	
//	printf("结束FFT算法***************************************************************************************************************\r\n");

	//读取峰值点的横坐标  结果的物理意义为 
	 s1_max_index = find_max_num_index(s1, 30);
//	printf("%d\r\n",s1_max_index);
//	printf("%d\r\n",s2_max_index);

		//心率计算		
		Heart_Rate = 60.00 * ((100.0 * s1_max_index )/ 512.00);		
		g_blooddata.heart = Heart_Rate;

		//血氧含量计算			
		R = (ac_ir*dc_red)/(ac_red*dc_ir);
		sp02_num =-45.060*R*R+ 30.354 *R + 94.845;
		g_blooddata.SpO2 = sp02_num;
			
}


void blood_Loop(void)
{
	static u8 stable_windows=0;
	static u8 last_heart=0;
	static u8 last_window_valid=0;
	static float last_spo2=0.0f;
	u8 current_valid=0;
	u8 heart_diff=0;
	float spo2_diff=0.0f;

	blood_data_update();
	if(!blood_signal_present)
	{
		g_blooddata.heart=0;
		g_blooddata.SpO2=0;
		heart_shuju=0;
		spo2_shuju=0;
		heart_data_valid=0;
		spo2_data_valid=0;
		stable_windows=0;
		last_window_valid=0;
		return;
	}

	blood_data_translate();
	g_blooddata.SpO2 = (g_blooddata.SpO2 > 99.99) ? 99.99:g_blooddata.SpO2;
	heart_shuju=g_blooddata.heart;
	spo2_shuju=g_blooddata.SpO2;

	current_valid=(heart_shuju>=40 && heart_shuju<=220 &&
		spo2_shuju>=70.0f && spo2_shuju<=100.0f);
	if(!current_valid)
	{
		heart_data_valid=0;
		spo2_data_valid=0;
		stable_windows=0;
		last_window_valid=0;
		return;
	}

	if(heart_shuju>last_heart)heart_diff=heart_shuju-last_heart;
	else heart_diff=last_heart-heart_shuju;
	if(spo2_shuju>last_spo2)spo2_diff=spo2_shuju-last_spo2;
	else spo2_diff=last_spo2-spo2_shuju;

	if(!last_window_valid ||
		(heart_diff<=15 && spo2_diff<=3.0f))
	{
		if(stable_windows<2)stable_windows++;
	}
	else
	{
		stable_windows=1;
	}
	last_heart=heart_shuju;
	last_spo2=spo2_shuju;
	last_window_valid=1;

	heart_data_valid=(stable_windows>=2);
	spo2_data_valid=(stable_windows>=2);
}

