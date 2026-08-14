/*
 * TWI_INT.h
 *
 *  Created on: Aug 3, 2026
 *      Author: dell
 */

#ifndef MCAL_TWI_TWI_INT_H_
#define MCAL_TWI_TWI_INT_H_

void TWI_voidInit(void);

void TWI_voidEnable(void);
void TWI_voidDisable(void);

void TWI_voidInterruptEnable(void);
void TWI_voidInterruptDisable(void);

Std_ReturnType TWI_SendStartCondition(void);
Std_ReturnType TWI_SendRepeatedStartCondition(void);
void TWI_SendStopCondition(void);

Std_ReturnType TWI_SendSlaveAddressWrite(u8 Copy_u8SlaveAddress);
Std_ReturnType TWI_SendSlaveAddressRead(u8 Copy_u8SlaveAddress);
Std_ReturnType TWI_MasterWriteDataByte(u8 Copy_u8Data);

Std_ReturnType TWI_MasterReadDataByteAck(u8* Copy_pu8Data);
Std_ReturnType TWI_MasterReadDataByteNack(u8* Copy_pu8Data);

u8 TWI_u8GetStatusCode(void);

void TWI_voidSetSlaveAddress(u8 Copy_u8SlaveAddress);

void TWI_voidSetCallBack(void (*Copy_pVoidCallBack)(void));

#endif /* MCAL_TWI_TWI_INT_H_ */
