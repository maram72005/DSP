#include "main.h"
#include "mx_init.h"
#include "filter_Coeff.h"
#include "musique.h"

#define AUDIOFREQ_16K 		((uint32_t)16000U)  //AUDIOFREQ_16K = 16 Khz
#define BUFFER_SIZE_INPUT	4000
#define BUFFER_SIZE_OUTPUT	4000
#define BUFFER_SIZE_SINUS 	16000
#define BUFFER_SIZE_AUDIO	16000
#define AMPLITUDE			300
#define SAI_WAIT			100
#define TIME_START			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_SET)
#define TIME_STOP			HAL_GPIO_WritePin(GPIOA, GPIO_PIN_0, GPIO_PIN_RESET)
#define PI					3.141592


extern SAI_HandleTypeDef hsai_BlockA2;
extern SAI_HandleTypeDef hsai_BlockB2;
extern TIM_HandleTypeDef htim3;

int16_t sinusTable[BUFFER_SIZE_SINUS]  = { 0 };
int16_t audioTable[BUFFER_SIZE_SINUS]  = { 0 };
int16_t bufferInputRight[BUFFER_SIZE_INPUT] = { 0 };
int16_t bufferInputLeft[BUFFER_SIZE_INPUT]  = { 0 };
int16_t bufferOutputRight[BUFFER_SIZE_OUTPUT] = { 0 };
int16_t bufferOutputLeft[BUFFER_SIZE_OUTPUT] = { 0 };
int16_t echInputLeft   = 0;
int16_t echInputRight  = 0;
int16_t echOutputRight = 0;
int16_t echOutputLeft  = 0;

uint32_t index = BUFFER_SIZE_INPUT - 1;
uint32_t G = 0.5;

void passThrough(void);


void FIR_echo(void){
	echOutputLeft = bufferInputLeft[index]+ bufferInputLeft[index - 1]*G;
	echOutputRight = bufferInputRight[index]+ bufferInputRight[index - 1]*G;
}

void IIR_reverb(void){
	echOutputLeft = bufferInputLeft[index]+ bufferOutputLeft[index - 1]*G;
	echOutputRight = bufferInputRight[index]+ bufferOutputRight[index - 1]*G;


	bufferOutputRight[index] = echOutputRight;
	bufferOutputLeft[index] = echOutputLeft;
}

void passThrough(void){
	/* Reception des échantillons d'entrée */
	HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputLeft,1,SAI_WAIT);	// Left
	HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputRight,1,SAI_WAIT);	// Right

	bufferInputRight[index] = echInputRight ;
	bufferInputLeft[index] = echInputLeft;

	/*  Output = Input */


	/* filtre FIR echo*/
	//FIR_echo();
	/* filtre iir reverb */
	IIR_reverb();
	/* viellissement circulaire*/

	if (index == 1) {
		index =BUFFER_SIZE_INPUT - 1;
	}
	else {
		index --;
	}

	/* Envoi des échantillons de sortie */
	HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputLeft,1,SAI_WAIT);	// Left
	HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputRight,1,SAI_WAIT);	// Right
}


int main(void)
{
	SCB_EnableICache();
	SCB_EnableDCache();
	HAL_Init();
	BOARD_Init();

	while(1){
		passThrough();
	}

}


