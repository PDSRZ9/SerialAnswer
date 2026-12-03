#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#include <string.h>

size_t build_frame(uint8_t *frame,size_t capacity,uint8_t type,uint8_t seq,uint8_t len,uint8_t *data);
uint16_t crc16(uint8_t *data,size_t len);

int main ()
{
	 uint8_t frame[72];
	 uint8_t data[4]={0x00,0x00,0xb4,0x42};
	build_frame(frame,sizeof(frame),0x20,0x29,4,data);
	for(int i=0;i<sizeof(data)+8;i++)
	{
		printf("%02X",frame[i]);
	}	
}


size_t build_frame(uint8_t *frame,size_t capacity,uint8_t type,uint8_t seq,uint8_t len,uint8_t *data)
{
	//检查参数合规
	if(len+8>capacity)
	{
		return 0;
	}
	//填写固定段
	frame[0]=0xa5;
	frame[1]=0x5a;
	frame[2]=0x03;
        frame[3]=type;
        frame[4]=seq;
        frame[5]=len;
	//ctrl c data
	memcpy(&frame[6],data,len);
	//计算crc
	uint16_t crc=crc16(&frame[2],len+4);
	//写入crc
	frame[6+len]=crc%256;
	frame[7+len]=crc/256;
	return len+8;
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
