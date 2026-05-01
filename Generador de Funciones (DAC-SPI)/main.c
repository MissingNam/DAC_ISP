/*
 * Generador de Funciones (DAC-SPI).c
 *
 * Created: 21/4/2026 03:28:58
 * Author : jhare
 */ 

#define F_CPU 16000000L
#include <avr/io.h>
#include <avr/interrupt.h>
#include "PinLibrary/PinControl.h"
#include "DACLib/SPI.h"
#include "SenTable.h"

// Opciones de ondas
#define SENOIDAL 4
#define CUADRADA 1
#define TRIANGULAR 2
#define SIERRA 3

// Especificaciones DAC
#define DAC_MAX        4095
#define DAC_MID        2048    // Punto medio para señal centrada
#define DAC_MIN        0

// Esto deberia estabilizar a 100Hz
#define TIMER1_PRESCALER_8   (1 << CS11)
#define TIMER1_TOP           77

// Controles
volatile uint8_t modeFlag = 1;
volatile uint8_t lastFlag = 1;
volatile uint16_t counter = 0;
volatile uint8_t updateDAC = 0;

// Declaraciones
void setUP(void);
void initTimer1(void);
void checkMode(void);
void dacOutput(uint16_t value);
uint16_t computeSample(void);

// Ciclo Principal
int main(void){
	// Configurar
	setUP();
	SPI_MasterInit();
	initTimer1();
	sei();
    
	// Ejecutar
    while(1){
		// Verificar seleccion
		checkMode();
		if(lastFlag != modeFlag){
			counter = 0;
			lastFlag = modeFlag;
		}
		
		// Enviar salida de informacion a DAC
		if(updateDAC){
			updateDAC = 0;
			dacOutput(computeSample());
		}
    }
}

// Determiar inicio de calculo y posicion de onda
ISR(TIMER1_COMPA_vect){
	updateDAC = 1;
	
	counter++;
	if(counter >= LUT_SIZE)
		counter = 0;
}

// Establecer pines de seleccion Pull-Up
void setUP(){
	// Pines Selectores de modos
	pinMode('D',0,INPUT);
	pinMode('D',1,INPUT);
	pinMode('D',2,INPUT);
	pinMode('D',3,INPUT);
	
	PORTD |= (1 << PD0) | (1 << PD1) | (1 << PD2) | (1 << PD3);
}

// Verificiar seleccion actual
void checkMode(){
	uint8_t cuad = readPinStatus('D',0);
	uint8_t tri = readPinStatus('D',1);
	uint8_t sierra = readPinStatus('D',2);
	uint8_t senoid = readPinStatus('D',3);
	
	if(cuad == 0){
		modeFlag = CUADRADA;
	}else if(tri == 0){
		modeFlag = TRIANGULAR;
	}else if(sierra == 0){
		modeFlag = SIERRA;
	}else if(senoid == 0){
		modeFlag = SENOIDAL;
	}
}

// Enviar valor digital a DAC por SPI
void dacOutput(uint16_t value){
	int data_high = 0b00110000;
	data_high |= 0x0f & (value>>8);
	int data_low = value;
	PORTB &= ~(1<<PINB2);
	SPI_MasterTransmit(data_high);
	SPI_MasterTransmit(data_low);
	PORTB |= (1<<PINB2);
}

// Incializar Timer 1 como comparador
void initTimer1(void){
	TCCR1A = 0;
	TCCR1B = (1 << WGM12) | TIMER1_PRESCALER_8;  // CTC + prescaler /8
	OCR1A  = TIMER1_TOP;
	TIMSK1 = (1 << OCIE1A); // Habilitar interrupción
}

// Generar funciones
uint16_t computeSample(void){
	uint16_t idx = counter;  

	switch (modeFlag){
		case SENOIDAL: // Regresar onda senoidal
			return sineTable[idx];
		
		case CUADRADA: // Regresar onda cuadrada
			return (idx < LUT_SIZE / 2) ? DAC_MAX : DAC_MIN;

		case TRIANGULAR: // Regresar onda triangular
			if (idx < LUT_SIZE / 2){
				// Subida
				return (uint16_t)((uint32_t)idx * DAC_MAX / (LUT_SIZE / 2 - 1));
			}else{
				// Bajada
				return (uint16_t)((uint32_t)(LUT_SIZE - 1 - idx) * DAC_MAX/ (LUT_SIZE / 2 - 1));
			}
		
		case SIERRA: // Regresar onda de diente de sierra
			return (uint16_t)(idx * (DAC_MAX / (LUT_SIZE - 1)));

		default:
			return DAC_MIN;
	}
}