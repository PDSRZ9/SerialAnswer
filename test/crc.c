#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
uint16_t crc16(uint8_t *data,size_t len);

int main()
{
	uint8_t data[9]={0x31,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39};
	uint16_t crc=crc16(data,9);
	printf("%X",crc);
	

	return 0;
}

uint16_t crc16(uint8_t *data,size_t len)
{
	uint16_t init=0xffff;
	for(size_t i=0;i<len;i++)
	{
		
		init^=data[i]<<8;
		for(int j=0;j<8;j++)
		{
			if(init&0x8000)
			{
				init=(init<<1)^0x1021;
			}
			else
			{
				init<<=1;
			}
			
		}
	}
	return init;
}
