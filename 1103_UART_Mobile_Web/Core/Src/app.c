#include "app.h"
#include "dht11.h"
#include "lcd.h"
#include <stdio.h>
#include <string.h>
volatile Clock clock_now={26,11,28,6,9,0,0};
volatile uint32_t uart_bytes,uart_frames,uart_rejected,uart_errors,uart_overflows;
volatile uint32_t key_counts[3],scan_ticks;
static uint8_t rx,queue[128],packet[7],pos,ack;
static volatile uint16_t head,tail;
static volatile uint32_t key_at[3];
static volatile uint8_t key_pending[3];
static const char * const week_names[]={"Monday","Tuesday","Wednesday","Thursday","Friday","Saturday","Sunday"};
char display_time[16],display_date[48],display_temperature[32],display_humidity[32],display_status[48];
static Clock snapshot(void)
{
 Clock c;uint32_t enabled=NVIC_GetEnableIRQ(TIM6_DAC_IRQn);
 HAL_NVIC_DisableIRQ(TIM6_DAC_IRQn);c=clock_now;
 if(enabled)HAL_NVIC_EnableIRQ(TIM6_DAC_IRQn);
 return c;
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *u)
{
 if(u->Instance!=USART1)return;
 uint16_t next=(head+1u)&127u;
 if(next==tail)++uart_overflows;
 else{queue[head]=rx;__DMB();head=next;}
 if(HAL_UART_Receive_IT(u,&rx,1)!=HAL_OK)++uart_errors;
}
void HAL_UART_ErrorCallback(UART_HandleTypeDef *u)
{
 if(u->Instance!=USART1)return;
 ++uart_errors;
 __HAL_UART_CLEAR_OREFLAG(u);
 HAL_UART_AbortReceive(u);HAL_UART_Receive_IT(u,&rx,1);
}
void App_KeyIRQ(uint16_t pin)
{
 for(unsigned i=0;i<3;++i)if(pin==(1u<<i)){
   if(!key_pending[i]){key_at[i]=HAL_GetTick();key_pending[i]=1;}
 }
}
static void keys_task(void)
{
 for(unsigned i=0;i<3;++i)if(key_pending[i] && HAL_GetTick()-key_at[i]>=25){
   key_pending[i]=0;
   if(HAL_GPIO_ReadPin(GPIOE,(uint16_t)(1u<<i))!=GPIO_PIN_RESET)continue;
   uint32_t enabled=NVIC_GetEnableIRQ(TIM6_DAC_IRQn);HAL_NVIC_DisableIRQ(TIM6_DAC_IRQn);
   if(i==0)clock_now.hour=(clock_now.hour+1)%24;
   if(i==1)clock_now.minute=(clock_now.minute+1)%60;
   if(i==2)clock_now.second=(clock_now.second+1)%60;
   ++key_counts[i];if(enabled)HAL_NVIC_EnableIRQ(TIM6_DAC_IRQn);
 }
}
static void send_line(const char *s)
{
 if(HAL_UART_Transmit(&huart1,(uint8_t*)s,(uint16_t)strlen(s),100)!=HAL_OK)++uart_errors;
}
static void uart_task(void)
{
 char line[64];
 while(tail!=head){
  uint8_t b=queue[tail];tail=(tail+1u)&127u;++uart_bytes;
  ++ack;snprintf(line,sizeof line,"ACK,%u\r\n",(unsigned)ack);send_line(line);
  if(b==0xff){pos=0;send_line("TIME,INVALID\r\n");continue;}
  packet[pos++]=b;
  if(pos==7){
   pos=0;
   if(Clock_Valid(packet)){
    Clock c;memcpy(&c,packet,7);
    uint32_t enabled=NVIC_GetEnableIRQ(TIM6_DAC_IRQn);HAL_NVIC_DisableIRQ(TIM6_DAC_IRQn);
    clock_now=c;if(enabled)HAL_NVIC_EnableIRQ(TIM6_DAC_IRQn);++uart_frames;
    send_line("TIME,OK\r\n");
   }else{++uart_rejected;send_line("TIME,INVALID\r\n");}
  }
 }
}
static void report_task(void)
{
 static uint32_t previous=0;
 char line[96];
 if(!dht11.completed_ms || dht11.completed_ms==previous)return;
 previous=dht11.completed_ms;
 if(dht11.status==0){
  int t=dht11.temperature10;unsigned a=(unsigned)(t<0?-t:t);
  snprintf(line,sizeof line,"ENV,%lu,%s%u.%u,%u.%u\r\n",(unsigned long)dht11.successes,t<0?"-":"",a/10,a%10,(unsigned)dht11.humidity10/10,(unsigned)dht11.humidity10%10);
 }else snprintf(line,sizeof line,"ERR,%u\r\n",(unsigned)dht11.status);
 send_line(line);
}
static void display_task(void)
{
 static Clock last={0};static uint32_t last_sensor=0xffffffffu,last_draw;
 uint32_t now=HAL_GetTick();if(now-last_draw<50)return;last_draw=now;
 Clock c=snapshot();
 if(c.hour!=last.hour || c.minute!=last.minute || c.second!=last.second || !display_time[0]){
   snprintf(display_time,sizeof display_time,"%02u:%02u:%02u",c.hour,c.minute,c.second);
   LCD_Text(96,64,display_time,32,RED,GREEN);
 }
 if(c.year!=last.year || c.month!=last.month || c.day!=last.day || c.week!=last.week){
   snprintf(display_date,sizeof display_date,"%04u-%02u-%02u %s",2000u+c.year,c.month,c.day,week_names[c.week-1]);
   LCD_Fill(0,100,320,16,WHITE);
   LCD_Text((320-strlen(display_date)*8)/2,100,display_date,16,BLUE,WHITE);
 }
 last=c;
 if(dht11.completed_ms!=last_sensor){
   last_sensor=dht11.completed_ms;
   if(dht11.valid){
     int t=dht11.temperature10,abs_t=t<0?-t:t;
     snprintf(display_temperature,sizeof display_temperature,"Temp: %s%d.%d C",t<0?"-":"",abs_t/10,abs_t%10);
     snprintf(display_humidity,sizeof display_humidity,"Humi: %u.%u %%",dht11.humidity10/10,dht11.humidity10%10);
   }else{strcpy(display_temperature,"Temp: --.- C");strcpy(display_humidity,"Humi: --.- %");}
   const char *status=dht11.status==0?"OK":dht11.status==1?"TIMEOUT":dht11.status==2?"PULSE ERROR":dht11.status==3?"CHECKSUM ERROR":"WAITING";
   snprintf(display_status,sizeof display_status,"DHT11: %s%s",status,dht11.status && dht11.valid?" (last value)":"");
   LCD_Fill(0,120,320,48,BLUE);LCD_Fill(0,208,320,16,BLUE);
   LCD_Text(16,120,display_temperature,24,WHITE,BLUE);
   LCD_Text(16,144,display_humidity,24,WHITE,BLUE);
   LCD_Text(16,208,display_status,16,WHITE,BLUE);
 }
}
void App_Init(void)
{
 LCD_Init();LCD_Fill(0,0,320,120,WHITE);LCD_Fill(0,120,320,120,BLUE);
 const char *title="USART Clock + DHT11 Monitor";
 LCD_Text((320-strlen(title)*8)/2,24,title,16,BLUE,WHITE);
 DHT11_Init();HAL_UART_Receive_IT(&huart1,&rx,1);
}
void App_Task(void)
{
 uart_task();keys_task();DHT11_Task();report_task();display_task();
}
