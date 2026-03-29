/*
 * circular_buffer.h
 *
 *  Created on: 28-Mar-2026
 *      Author: ASUS
 */

#ifndef INC_CIRCULAR_BUFFER_H_
#define INC_CIRCULAR_BUFFER_H_

#include "main.h"

#define UART_BUFFER_SIZE 100
#define NULL_VALUE 0


typedef struct
{
	unsigned char buffer[UART_BUFFER_SIZE];
	__IO uint32_t head;
	__IO uint32_t tail;

}circular_buffer;

typedef enum
{
	VCOM_UART=0,
	ESP32_UART
}portType;


void circular_buffer_init();
void buff_store_char(unsigned char c, circular_buffer *buff);
void buff_clear(portType uart );
int buffer_read(portType uart);
int buffer_peak(portType uart);
void buffer_write(portType uart, unsigned char c);
int buffer_number_data(portType uart);
void buffer_send_string(const char *s, portType uart);
void get_string(uint8_t num_of_chars,uint8_t* dest_buffer);
int is_response(char *str);
static void get_first_char(char *str);

#endif /* INC_CIRCULAR_BUFFER_H_ */
