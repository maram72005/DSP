#include "main.h"
#include "mx_init.h"
#include "filter_Coeff.h"
#include "musique.h"

#define AUDIOFREQ_16K 		((uint32_t)16000U)  //AUDIOFREQ_16K = 16 Khz
#define BUFFER_SIZE_INPUT	4000
#define BUFFER_SIZE_OUTPUT	4000
#define BUFFER_SIZE_SINUS 	16000
#define BUFFER_SIZE_AUDIO	16000
#define AMPLITUDE			3000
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
uint32_t index_musique = TAILLE_MUSIQUE-1;
uint32_t G = 0.5;

void passThrough(void);
void FIR_echo(void);
void IIR_reverb(void);
uint32_t calculNbEchPeriod(uint32_t frequence);
uint32_t calculNbEchNote(float duree);
void notePlayClassic(uint32_t frequence,float duree);


void FIR_echo(void){
	bufferInputRight[index] = echInputRight ;
	bufferInputLeft[index] = echInputLeft;
	echOutputLeft = bufferInputLeft[index]+ bufferInputLeft[index - 1]*G;
	echOutputRight = bufferInputRight[index]+ bufferInputRight[index - 1]*G;
}

void IIR_reverb(void){
	bufferInputRight[index] = echInputRight ;
	bufferInputLeft[index] = echInputLeft;
	echOutputLeft = bufferInputLeft[index]+ bufferOutputLeft[index - 1]*G;
	echOutputRight = bufferInputRight[index]+ bufferOutputRight[index - 1]*G;


	bufferOutputRight[index] = echOutputRight;
	bufferOutputLeft[index] = echOutputLeft;
}

uint32_t calculNbEchPeriod(uint32_t frequence){
	return (AUDIOFREQ_16K / frequence);
}


uint32_t calculNbEchNote(float duree){
	return (AUDIOFREQ_16K * duree);
}

void notePlayClassic(uint32_t frequence,float duree){
	uint32_t nbechperiod = calculNbEchPeriod(frequence);
	uint32_t nbechnote = calculNbEchNote(duree);
	for (uint32_t index_note = 0; index_note < nbechnote; ++index_note) {
		HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputLeft,1,SAI_WAIT);	// Left
		HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputRight,1,SAI_WAIT);	// Right

		echOutputLeft = AMPLITUDE *sin((2*index*PI)/nbechperiod);
		TIME_START;
		echOutputRight = AMPLITUDE *sin((2*index*PI)/nbechperiod);
		TIME_STOP;
		if (index == 1) {
			index =BUFFER_SIZE_INPUT - 1;
		}
		else {
			index --;
		}


		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputLeft,1,SAI_WAIT);	// Left
		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputRight,1,SAI_WAIT);	// Right

	}






}
void musicPlay(struct note musique[TAILLE_MUSIQUE]){


	for (uint32_t index_musique = 0; index_musique < TAILLE_MUSIQUE; ++index_musique) {
		uint32_t duree = musique[index_musique].dureeNote;
		uint32_t frequence = musique[index_musique].freqNote;
		notePlayClassic(frequence,duree);
	}

}

void initSinusTable(void){
	for (uint32_t index_music = 0; index_music < BUFFER_SIZE_SINUS; ++index_music) {
		sinusTable[index_music] = AMPLITUDE *sin((2*index_music*PI)/BUFFER_SIZE_SINUS);

	}
}

void notePlayDDS(uint32_t frequence , float duree){

	uint32_t saut = frequence;
	uint32_t nbechnote = calculNbEchNote(duree);
	uint32_t index_2 = 0;
	for (uint32_t index_note = 0; index_note < nbechnote; ++index_note) {

		//for (uint32_t index_2 = 0; index_2 < BUFFER_SIZE_SINUS;index_2= index_2+saut) {
			HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputLeft,1,SAI_WAIT);	// Left
			HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputRight,1,SAI_WAIT);	// Right

			if (index_2+saut >= BUFFER_SIZE_SINUS) {
				index_2 = 0;
			} else {
				index_2 =  index_2+saut;
			}

			echOutputLeft = sinusTable[index_2];
			TIME_START;
			echOutputRight =sinusTable[index_2];
			TIME_STOP;

			HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputLeft,1,SAI_WAIT);	// Left
			HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputRight,1,SAI_WAIT);	// Right



		//}
	}
}

void musicPlayDDS(struct note musique[TAILLE_MUSIQUE]){
	for (uint32_t index_musique = 0; index_musique < TAILLE_MUSIQUE; ++index_musique) {
			float duree = musique[index_musique].dureeNote;
			uint32_t frequence = musique[index_musique].freqNote;
			notePlayDDS(frequence,duree);
	}
}

//FILTRE IIR

void notePlayIIR(uint32_t frequence , float duree){

	uint32_t nbechnote = calculNbEchNote(duree);
	uint32_t index = 2;
	float x = (2*PI*frequence)/BUFFER_SIZE_AUDIO;
	float a1 = - sin(2*x)/sin(x);
	uint16_t  a2 = 1;

	bufferOutputLeft[0] = 0;
	bufferOutputRight[0] = 0;
	bufferOutputLeft[1] = 0.1564*AMPLITUDE;
	bufferOutputRight[1] =  0.1564*AMPLITUDE;

	float output = 0;

	for (uint32_t index_note = 0; index_note < nbechnote; ++index_note) {

			HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputLeft,1,SAI_WAIT);	// Left
			HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputRight,1,SAI_WAIT);	// Right
			TIME_START;
			if(index==0){
				output = -bufferOutputLeft[BUFFER_SIZE_INPUT - 2]*a2 - bufferOutputLeft[BUFFER_SIZE_INPUT - 1]*a1;
			}
			else if (index == 1) {
				output = -bufferOutputLeft[BUFFER_SIZE_INPUT - 1]*a2 - bufferOutputLeft[0]*a1;
			}
			else {
				output = -bufferOutputLeft[index - 2]*a2 - bufferOutputLeft[index - 1]*a1;
			}


			if(output < 0) {
				output = output - 0.5;
			} else {
				output = output + 0.5;
			}

			bufferOutputLeft[index] = output;
			bufferOutputRight[index] = output;

			echOutputLeft = bufferOutputLeft[index];
			echOutputRight = bufferOutputRight[index];
			TIME_STOP;

			if (index == BUFFER_SIZE_INPUT) {
				index =0;
			}
			else {
				index++;
			}


			HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputLeft,1,SAI_WAIT);	// Left
			HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputRight,1,SAI_WAIT);	// Right

		}



}

void musicPlayIIR(struct note musique[TAILLE_MUSIQUE]){
	for (uint32_t index_musique = 0; index_musique < TAILLE_MUSIQUE; ++index_musique) {
			float duree = musique[index_musique].dureeNote;
			uint32_t frequence = musique[index_musique].freqNote;
			notePlayIIR(frequence,duree);
	}
}

void audioCreate(void){
	uint32_t frequenceIIR = 1500;
	uint32_t frequenceclassic = 350;
	uint32_t nbechperiodclassic = calculNbEchPeriod(frequenceclassic);
	uint32_t frequenceDDS = 587;
	float  tab_IIR[BUFFER_SIZE_SINUS] = {0};

	float x = (2*PI*frequenceIIR)/BUFFER_SIZE_AUDIO;
	float a1 = - sin(2*x)/sin(x);
	uint16_t  a2 = 1;
	uint32_t index_2 = 0;
	initSinusTable();

	//tab_IIR[0] = 0;
	//tab_IIR[1] = 0.1564*AMPLITUDE;

	bool tour_1 = true;

	for (uint32_t i = 0; i < BUFFER_SIZE_SINUS; ++i) {
		float classic =  AMPLITUDE * sin((2*i*PI)/nbechperiodclassic);

		float IIR;
		audioTable[i]=0;
		if(i==0){
			if (tour_1) {
				tab_IIR[0] = 0;
			} else {
				tab_IIR[i] = - tab_IIR[BUFFER_SIZE_INPUT - 2]*a2 -  tab_IIR[BUFFER_SIZE_INPUT - 1]*a1;
			}
		}
		else if (i == 1) {
			if (tour_1) {
				tab_IIR[1] = 0.1564*AMPLITUDE;
				tour_1 = false;
			} else {
				tab_IIR[i] = - tab_IIR[BUFFER_SIZE_INPUT - 1]*a2 -  tab_IIR[0]*a1;
			}
		}
		else {
			 tab_IIR[i] = - tab_IIR[i - 2]*a2 -  tab_IIR[i - 1]*a1;
		}


		if(tab_IIR[i]  < 0) {
			IIR  = tab_IIR[i]  - 0.5;
		} else {
			IIR  = tab_IIR[i]  + 0.5;
		}



		int16_t DDS = sinusTable[index_2];
		index_2 = (index_2+ frequenceDDS) % BUFFER_SIZE_SINUS;
		/*
		if (index_2+ frequenceDDS >= BUFFER_SIZE_SINUS) {
			index_2 = 0;
		} else {
			index_2 =  index_2+ frequenceDDS;
		}
		*/

		//+ DDS + IIR

		//classic + DDS +
		audioTable[i] = DDS + classic +IIR ;

	}
}
void audioTablePlay(void){

	for (uint32_t i = 0; i < BUFFER_SIZE_SINUS; ++i) {
		HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputLeft,1,SAI_WAIT);	// Left
		HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputRight,1,SAI_WAIT);	// Right
		echOutputLeft =  audioTable[i];
		echOutputRight = audioTable[i];
		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputLeft,1,SAI_WAIT);	// Left
		HAL_SAI_Transmit(&hsai_BlockA2,(uint8_t *)&echOutputRight,1,SAI_WAIT);	// Right

	}
}

void passThrough(void){
	/* Reception des échantillons d'entrée */
	HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputLeft,1,SAI_WAIT);	// Left
	HAL_SAI_Receive (&hsai_BlockB2,(uint8_t *)&echInputRight,1,SAI_WAIT);	// Right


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
	initSinusTable();
	audioCreate();
	while(1){


		/*
		for (uint32_t index_musique = 0; index_musique < TAILLE_MUSIQUE; ++index_musique) {
			float duree = musique[index_musique].dureeNote;
			uint32_t frequence = musique[index_musique].freqNote;
			notePlayClassic(frequence,duree);
		}*/
		//musicPlayDDS(musique);
		//notePlayDDS(1046,0.6);
		//notePlayIIR(494,0.5);
		//musicPlayIIR(musique);

		audioTablePlay();
		/*
		notePlayClassic(musique[0].freqNote, musique[0].dureeNote);
		notePlayClassic(musique[1].freqNote, musique[1].dureeNote);
		*/

		//passThrough();





	}

}


