/* Nonblocking PC13 single-wire driver. Interrupts stay enabled throughout. */
#include "dht11.h"
#include "clock_model.h"
#include <string.h>
volatile DHT11_Data dht11;
static uint32_t due,started;
static uint8_t phase;
static volatile uint8_t collecting, count, bad;
static volatile uint32_t rising;
static volatile uint8_t bytes[5];
static void release_line(void)
{
 GPIO_InitTypeDef g={0};
 HAL_GPIO_WritePin(GPIOC,GPIO_PIN_13,GPIO_PIN_SET);
 g.Pin=GPIO_PIN_13;g.Mode=GPIO_MODE_IT_RISING_FALLING;
 g.Pull=GPIO_PULLUP;HAL_GPIO_Init(GPIOC,&g);
 __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_13);
}
void DHT11_Init(void)
{
 __HAL_RCC_GPIOC_CLK_ENABLE();__HAL_RCC_SYSCFG_CLK_ENABLE();
 CoreDebug->DEMCR|=CoreDebug_DEMCR_TRCENA_Msk;
 DWT->CYCCNT=0;DWT->CTRL|=DWT_CTRL_CYCCNTENA_Msk;
 HAL_NVIC_SetPriority(EXTI15_10_IRQn,1,0);HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
 release_line();dht11.status=4;due=HAL_GetTick()+2100;
}
void DHT11_EdgeIRQ(void)
{
 uint32_t now=DWT->CYCCNT, width;
 if(!collecting)return;
 if(GPIOC->IDR&GPIO_PIN_13){rising=now;return;}
 if(!rising)return;
 width=(now-rising)/(SystemCoreClock/1000000u);rising=0;
 if(count==0){
   /* Ignore host release (<40 us); sensor response high is about 80 us. */
   if(width>=50 && width<=120)count=1;
   return;
 }
 if(count<=40){
   if(width<10 || width>110)bad=2;
   unsigned bit=count-1;
   bytes[bit/8]=(uint8_t)((bytes[bit/8]<<1)|(width>50));
   ++count;
   if(count==41)collecting=0;
 }
}
void DHT11_Task(void)
{
 uint32_t now=HAL_GetTick();GPIO_InitTypeDef g={0};
 if(phase==0){
   if((int32_t)(now-due)<0)return;
   collecting=0;EXTI->IMR&=~GPIO_PIN_13;
   HAL_GPIO_WritePin(GPIOC,GPIO_PIN_13,GPIO_PIN_RESET);
   g.Pin=GPIO_PIN_13;g.Mode=GPIO_MODE_OUTPUT_OD;g.Pull=GPIO_PULLUP;
   g.Speed=GPIO_SPEED_FREQ_LOW;HAL_GPIO_Init(GPIOC,&g);
   started=now;phase=1;
 }else if(phase==1){
   if(now-started<20)return;
   count=0;bad=0;rising=0;
   for(unsigned i=0;i<5;++i)bytes[i]=0;
   collecting=1;release_line();started=now;phase=2;
 }else{
   if(collecting && now-started<10)return;
   collecting=0;uint8_t r[5];int16_t t;uint16_t h;
   for(unsigned i=0;i<5;++i)r[i]=bytes[i];
   uint8_t status=count!=41?1:bad;
   if(!status)status=(uint8_t)DHT_Decode(r,&t,&h);
   if(!status){
     for(unsigned i=0;i<5;++i)dht11.raw[i]=r[i];
     dht11.temperature10=t;dht11.humidity10=h;dht11.valid=1;++dht11.successes;
   }else ++dht11.failures;
   dht11.status=status;dht11.completed_ms=now;
   due=now+2100;phase=0;
 }
}
