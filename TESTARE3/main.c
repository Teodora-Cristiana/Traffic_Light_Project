/*
 * Traffic Light.c
 *
 * Created: 14/12/2025 00:01:10
 * Author : teose
 */ 

#include <avr/io.h>
#include <avr/interrupt.h>

int sem = 0;      // 0 = oprit, 1 = pornit
int stare = 0;
/*
0 = NS verde
1 = NS galben
2 = EW verde
3 = EW galben
*/


int ms = 0;
int timp_ramas = 0;
int noapte=0;
int blink_ms=0;
int blink_on=0;

int timp_verde  = 5;
int timp_galben = 2;

// ----------------DISPLAY------------------
void display(int cifra)
{
	PORTA &= 0b11110000;  
	PORTC &= 0b00000000;

	switch(cifra)
	{
		case 0: PORTC = 0b00111111; break;
		case 1: PORTC = 0b00000110; break;
		case 2: PORTC = 0b01011011; break;
		case 3: PORTC = 0b01001111; break;
		case 4: PORTC = 0b01100110; break;
		case 5: PORTC = 0b01101101; break;
		case 6: PORTC = 0b01111101; break;
		case 7: PORTC = 0b00000111; break;
		case 8: PORTC = 0b01111111; break;
		case 9: PORTC = 0b01101111; break;
		case 10: PORTC = 0b01000000; break; // "-"
	}

	PORTA |= 0b00000010;    
}

// ---------------SEMAFOARE------------------

void semafor_NS(int r, int y, int g)
{
	PORTD &= ~((1<<0)|(1<<1)|(1<<4));
	PORTB &= ~((1<<0)|(1<<1)|(1<<2));

	if(r){ PORTD|=(1<<0); PORTB|=(1<<2); }
	if(y){ PORTD|=(1<<1); PORTB|=(1<<1); }
	if(g){ PORTD|=(1<<4); PORTB|=(1<<0); }
}

void semafor_EV(int r, int y, int g)
{
	PORTD &= ~((1<<5)|(1<<6)|(1<<7));
	PORTB &= ~((1<<3)|(1<<4)|(1<<5));

	if(r){ PORTD|=(1<<5); PORTB|=(1<<5); }
	if(y){ PORTD|=(1<<6); PORTB|=(1<<4); }
	if(g){ PORTD|=(1<<7); PORTB|=(1<<3); }
}

//--------BUTON OPRIRE / PORNIRE--------------
ISR(INT0_vect) // PD2
{
	sem = !sem;

	if(sem==0)   //oprit
	{
		semafor_EV(0,0,0);
		semafor_NS(0,0,0);
		stare = 0;
		ms = 0;
	}
	else      
	{
		stare = 0;
		ms = 0;
		timp_ramas = timp_verde;

		semafor_NS(0,0,1);
		semafor_EV(1,0,0);
		display( timp_ramas);
	}
}

//-------------MOD NOAPTE---------------

ISR(INT1_vect)
{
	noapte = !noapte;
	blink_ms = 0;
	blink_on = 0;

	if(noapte)  // merge
	{
		sem = 1; 
		semafor_NS(0,1,0);
		semafor_EV(0,1,0);
	}
	else        // revin la ala classic
	{
		stare = 0;
		ms = 0;
		timp_ramas = timp_verde;
		semafor_NS(0,0,1);
		semafor_EV(1,0,0);
	}
}



ISR(TIMER0_COMP_vect)
{
	if(sem==0)
	{
		display(10);   // "-" pe PA1
		return;
	}
	
if(noapte==1)
{
	display(10);

	if(blink_ms >= 499)
	{
		blink_ms = 0;
		blink_on ^= 1;

		if(blink_on)
		{
			semafor_NS(0,1,0);
			semafor_EV(0,1,0);
		}
		else
		{
			semafor_NS(0,0,0);
			semafor_EV(0,0,0);
		}
	}
	else
	blink_ms++;
	return; // nu mai trece la aia normala
}

	display(timp_ramas);

	
	if(ms == 999)
	{
		timp_ramas--;
		ms = 0;
		
		if(timp_ramas == 0)
		{
// trecem la urm. stare
			if(stare == 0)
			{
				stare = 1;
				timp_ramas = timp_galben;
			}
			else if(stare == 1)
			{
				stare = 2;
				timp_ramas = timp_verde;
			}
			else if(stare == 2)
			{
				stare = 3;
				timp_ramas = timp_galben;
			}
			else if(stare == 3)
			{
				stare = 0;
				timp_ramas = timp_verde;
			}
		}

		switch(stare)
		{
			case 0: semafor_NS(0,0,1); semafor_EV(1,0,0); break;
			case 1: semafor_NS(0,1,0); semafor_EV(1,0,0); break;
			case 2: semafor_NS(1,0,0); semafor_EV(0,0,1); break;
			case 3: semafor_NS(1,0,0); semafor_EV(0,1,0); break;
		}
	}
	else
	ms++;
}


void init_timer0()
{
	TCCR0 = 0b00001011; // CTC, prescaler 64
	TCNT0 = 0;
	OCR0  = 124;        // 1 ms
	TIMSK |= 0b00000010; // OC Interrupt Enable NEAPARAT PT CTC
	SREG = 1<<7;; // Intreruperi Globale activate
}

void init_INT0()
{
	SREG|=1<<7;
	GICR  |= (1<<6); // Intrerupere externa INT0 enable
	MCUCR |= 0b00000011; //front crescator
}

void init_INT1()
{
	SREG|=1<<7;
	GICR  |= (1<<7); // Intrerupere externa INT1 enable
	MCUCR |= 0b00001100; //front crescator
}


int main(void)
{
	DDRA = 0b00000010;		// digit pe PA1
	DDRC = 0b11111111;      // segmente
	
	DDRB = 0xFF;
	DDRD = 0xFF;
	
	DDRD &= ~(1<<2);
	init_INT0();
	
	DDRD &= ~(1<<3);
	init_INT1();
	
	init_timer0();

	while(1)
	{
	}
}
