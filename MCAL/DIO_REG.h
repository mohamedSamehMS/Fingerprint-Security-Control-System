/*
 * DIO_REG.h
 */

#ifndef MCAL_DIO_REG_H_
#define MCAL_DIO_REG_H_

/* PORT A*/
#define PORTA_Register        *((volatile u8*)0x3B)
#define DDRA_Register  		  *((volatile u8*)0x3A)
#define PINA_Register		  *((volatile u8*)0x39)


/* PORT B*/
#define PORTB_Register        *((volatile u8*)0x38)
#define DDRB_Register  		  *((volatile u8*)0x37)
#define PINB_Register		  *((volatile u8*)0x36)


/* PORT C*/
#define PORTC_Register        *((volatile u8*)0x35)
#define DDRC_Register  		  *((volatile u8*)0x34)
#define PINC_Register		  *((volatile u8*)0x33)


/* PORT D*/
#define PORTD_Register        *((volatile u8*)0x32)
#define DDRD_Register  		  *((volatile u8*)0x31)
#define PIND_Register		  *((volatile u8*)0x30)





#endif /* MCAL_DIO_REG_H_ */
