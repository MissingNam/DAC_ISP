/*
 * IncFile1.h
 *
 * Created: 21/4/2026 03:54:51
 *  Author: jhare
 */ 


#ifndef INCFILE1_H_
#define INCFILE1_H_

void SPI_MasterInit();
void SPI_MasterTransmit(char);

void SPI_MasterInit(void)
{
	// SS, MOSI y SCK as OUTPUT
	DDRB |= (1<<PINB2)|(1<<PINB3)|(1<<PINB5);
	DDRB &= ~(1<<PINB4); // MISO as INPUT
	
	//SPI Mode
	SPCR |= (0<<CPOL)|(0<<CPHA);
	//Data order as MSF
	SPCR |= (0<<DORD);
	//clock as fck/2
	SPCR |= (0<<SPR1)|(0<<SPR0);
	// SPI Master enable
	SPCR |= (1<<SPE)|(1<<MSTR);
	// Setclock as fck/2
	SPSR |= (1<<SPI2X);
	// INterrupt Enable
	SPCR |= (0<<SPIE);
}

void SPI_MasterTransmit(char cData)
{
	// Start Trasnmision and wait
	SPDR = cData;
	while(!(SPSR & (1<<SPIF)));
}


#endif /* INCFILE1_H_ */