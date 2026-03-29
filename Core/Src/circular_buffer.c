#include "circular_buffer.h"
#include "string.h"


//circular buffer management for RX/TX buffer for VCOM port
circular_buffer vcom_rx_buffer= {{NULL_VALUE},NULL_VALUE,NULL_VALUE};
circular_buffer vcom_tx_buffer = {{NULL_VALUE},NULL_VALUE,NULL_VALUE};

//circular buffer management for RX/TX buffer for UART1 slave interface for ESP32
circular_buffer esp32_rx_buffer = {{NULL_VALUE},NULL_VALUE,NULL_VALUE};
circular_buffer esp32_tx_buffer = {{NULL_VALUE},NULL_VALUE,NULL_VALUE};

circular_buffer *_vcom_rx_buffer;
circular_buffer *_esp32_rx_buffer;
circular_buffer *_vcom_tx_buffer;
circular_buffer *_esp32_tx_buffer;

extern UART_HandleTypeDef huart1; //for ESP32
extern UART_HandleTypeDef huart2; //for VCOM

void circular_buffer_init()
{
	_vcom_rx_buffer=&vcom_rx_buffer;
	_esp32_rx_buffer=&esp32_rx_buffer;
	_vcom_tx_buffer=&vcom_tx_buffer;
	_esp32_tx_buffer=&esp32_tx_buffer;

	//Enable RX interrupts -  They are already enabled by HAL but just as a sanity
	__HAL_UART_ENABLE_IT(&huart1,UART_IT_RXNE);
	__HAL_UART_ENABLE_IT(&huart2,UART_IT_RXNE);
}

void buff_store_char(unsigned char c, circular_buffer *buff)
{
	int loc = (uint32_t)(buff->head + 1) % UART_BUFFER_SIZE;

	//check for no overflow
	if(loc != buff->tail)
	{
		buff->buffer[buff->tail]=c;
		buff->head=loc;
	}
}

//Clear the buffer
void buff_clear(portType uart)
{
	if(uart==VCOM_UART)
	{
		memset(_vcom_rx_buffer->buffer,'\0',UART_BUFFER_SIZE);
		_vcom_rx_buffer->head=0;
		_vcom_rx_buffer->tail=0; //TODO: This might not be needed
	}
	else if(uart==ESP32_UART)
	{
		memset(_esp32_rx_buffer->buffer,'\0',UART_BUFFER_SIZE);
		_esp32_rx_buffer->head=0;
		_esp32_rx_buffer->tail=0; //TODO: This might not be needed
	}

}

int buffer_peak(portType uart)
{
	if(uart==VCOM_UART)
	{
		if(_vcom_rx_buffer->head == _vcom_rx_buffer->tail)
			return -1;

		return _vcom_rx_buffer->buffer[_vcom_rx_buffer->tail];
	}
	else if(uart==ESP32_UART)
	{
		if(_esp32_rx_buffer->head == _esp32_rx_buffer->tail)
			return -1;

		return _esp32_rx_buffer->buffer[_esp32_rx_buffer->tail];
	}
	else
		return -1;

}

int buffer_read(portType uart)
{
	unsigned char ch=0;
	if(uart==VCOM_UART)
	{
		if(_vcom_rx_buffer->head == _vcom_rx_buffer->tail)
			return -1;
		ch = _vcom_rx_buffer->buffer[_vcom_rx_buffer->tail];
		_vcom_rx_buffer->tail = (uint32_t)(_vcom_rx_buffer->tail + 1) % UART_BUFFER_SIZE;

		return ch;
	}
	else if(uart==ESP32_UART)
	{
		if(_esp32_rx_buffer->head == _esp32_rx_buffer->tail)
			return -1;
		ch = _esp32_rx_buffer->buffer[_esp32_rx_buffer->tail];
		_esp32_rx_buffer->tail = (uint32_t)(_esp32_rx_buffer->tail + 1) % UART_BUFFER_SIZE;

		return ch;
	}
	else
		return -1;

}

void buffer_write(portType uart, unsigned char c)
{
	int loc=0;
	if(uart == VCOM_UART)
	{
		loc = (uint32_t)(_vcom_tx_buffer->head + 1) % UART_BUFFER_SIZE;

		//run in a while loop until the previous data is read
		while(loc == _vcom_tx_buffer->tail){}
		_vcom_tx_buffer->buffer[loc]=c;
		_vcom_tx_buffer->head=loc;

		//Enable TX interrupts -  They are already enabled by HAL but just as a sanity
		__HAL_UART_ENABLE_IT(&huart2,UART_IT_TXE);
	}
	else if(uart == ESP32_UART)
	{
		loc = (uint32_t)(_esp32_tx_buffer->head + 1) % UART_BUFFER_SIZE;

		//run in a while loop until the previous data is read
		while(loc == _esp32_tx_buffer->tail){}
		_esp32_tx_buffer->buffer[loc]=c;
		_esp32_tx_buffer->head=loc;

		//Enable TX interrupts -  They are already enabled by HAL but just as a sanity
		__HAL_UART_ENABLE_IT(&huart1,UART_IT_TXE);
	}

}

//fucntion to check the number of data
int buffer_number_data(portType uart)
{
	if(uart==VCOM_UART)
	{
		return (uint32_t)(UART_BUFFER_SIZE + _vcom_rx_buffer->head - _vcom_rx_buffer->tail)%UART_BUFFER_SIZE;
	}
	else if(uart==ESP32_UART)
	{
		return (uint32_t)(UART_BUFFER_SIZE + _esp32_rx_buffer->head - _esp32_rx_buffer->tail)%UART_BUFFER_SIZE;
	}
	return -1;
}

//This is to check for a particular response from a string. Like if we send an AT command and we are waiting for a particular reply
//We need to wait until we encounter that
static void get_first_char(char *str)
{
	//looping as long as buffer is not empty
	while(!buffer_number_data(ESP32_UART)){}

	//try until you get the first charcacter of string in the buffer
	while(buffer_peak(ESP32_UART) != str[0])
	{
		_esp32_rx_buffer->tail = (uint32_t)(_esp32_rx_buffer->tail + 1) % UART_BUFFER_SIZE;

		//looping as long as buffer is not empty
		while(!buffer_number_data(ESP32_UART)){}
	}
}

//function to check if a certain response is present in the buffer
int is_response(char *str)
{
	int curr_pos=0;
	int len=strlen(str);

	while(curr_pos!=len)
	{
		curr_pos=0;
		get_first_char(str);

		while(buffer_peak(ESP32_UART)==str[curr_pos])
		{
			curr_pos++;
			buffer_read(ESP32_UART);
			if(curr_pos==len)
				return 1; //success

			//Wait until data is in the buffer
			while(buffer_number_data(ESP32_UART));
		}
	}
	return -1;
}

//fucntionn to get a specified number of characters from a string
void get_string(uint8_t num_of_chars,uint8_t* dest_buffer)
{
	for(int i=0;i<num_of_chars;i++)
	{
		HAL_Delay(100);
		dest_buffer[i] =buffer_read(VCOM_UART);
	}
}

//fucntion to send a string to the buffer
void buffer_send_string(const char *s, portType uart)
{
	while(*s!='\0')
	{
		buffer_write(uart, *s++);
	}
}


