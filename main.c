
#include <stdio.h>
#include <termios.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
size_t process_buffer(uint8_t *buffer, size_t used,uint8_t *reply ,size_t *reply_len);
int parse_frame(uint8_t *buffer, size_t rx_len);
uint16_t crc16(uint8_t *data,size_t len);
size_t build_frame(uint8_t *frame,size_t capacity,uint8_t type,uint8_t seq,uint8_t len,uint8_t *data);
int open_serial(char *port);
int configure_serial(int fd);
typedef struct 
{
	uint16_t map_id;
	float angle[3];
	float speed;
	uint16_t threshold;
}Nameplate;
int parse_nameplate(uint8_t *reply, size_t reply_len, Nameplate *info);
typedef struct
{
    uint16_t sample_id;
    float actual_angle;
    float target_angle;
    uint16_t light[3];
    uint8_t moving;
    uint8_t repair_points;
} Sample;
void parse_sample(uint8_t *reply, Sample *s);
int main()
{
	//打开并配置串口
	char port[]="/dev/pts/1";
	int fd=open_serial(port);
	if(fd==-1)
	{
		return 1;
	}
	if(configure_serial(fd) == -1)
	{
   		 close(fd);
   		 return 1;
	}
	//
        uint8_t frame[72];
	float angle =275.8f;
        uint8_t data[4] ;
	memcpy (data,&angle,4);
        size_t frame_len = build_frame(frame,sizeof(frame),0x20,0x29,4, data);
	if(frame_len==0)
	{
		printf("build frame failed\n");
		close(fd);
		return 1;
	}
	//发送数据帧
	ssize_t tx_len=write(fd,frame,frame_len);
//	if(tx_len==-1)
//	{
//		perror("write");
//		close(fd);
//		return 1;
//	}
//	if((size_t)tx_len!=frame_len)
//	{
//		printf("发送不完整%zd %zu\n",tx_len,frame_len);
//		close(fd);
//		return 1;
//	}
//	printf("success %zd\n",tx_len);
	//接受应答
	uint8_t buffer[256];
	size_t used=0;
	uint8_t reply[72];
	size_t reply_len = 0;
	ssize_t rx_len=read(fd,buffer+used,sizeof(buffer)-used);
	printf("收到%zd字节\n",rx_len);
	//解帧
	if(rx_len>0)
	{
		used+=rx_len;
    	}
        used=process_buffer(buffer,used,reply,&reply_len);
/*	if(reply_len > 0)
	{
    		Sample sample;
		parse_sample(reply, &sample);
	
	printf("样本号：%u\n", (unsigned)sample.sample_id);
	printf("实际角度：%.2f\n", sample.actual_angle);
	printf("目标角度：%.2f\n", sample.target_angle);

	printf("第一路光强：%u\n", (unsigned)sample.light[0]);
	printf("第二路光强：%u\n", (unsigned)sample.light[1]);
	printf("第三路光强：%u\n", (unsigned)sample.light[2]);

	printf("转动状态：%u\n", sample.moving);
	printf("修复刻度：%u\n", sample.repair_points);
	}
	*/
	close(fd);
	return 0;
}


//crc计算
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


//构造数据帧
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

//打开串口
int open_serial(char *port)
{
	int fd=open(port,O_RDWR|O_NOCTTY);
	if(fd==-1)
	{
		perror("open serial");
		return -1;
	}
	return fd;
}

//配置串口
int configure_serial(int fd)
{
    struct termios tty;

    //获取当前配置
    if(tcgetattr(fd, &tty) == -1)
    {
        perror("tcgetattr");
        return -1;
    }

    // 设置原始模式
    cfmakeraw(&tty);

    //设置波特率
    cfsetispeed(&tty, B115200);
    cfsetospeed(&tty, B115200);

    //设置8N1，无流控
    tty.c_cflag &= ~(CSIZE | PARENB | CSTOPB | CRTSCTS);
    tty.c_cflag |= CS8 | CLOCAL | CREAD;

    tty.c_iflag &= ~(IXON | IXOFF | IXANY);

    //设置读取超时
    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 10;

    //应用配置
    if(tcsetattr(fd, TCSANOW, &tty) == -1)
    {
        perror("tcsetattr");
        return -1;
    }

    return 0;
}
int parse_frame(uint8_t *buffer, size_t rx_len)
{
    //检查最小帧长
	if(rx_len<8)
	{
		return 0;
	}
    //检查同步字
	if(buffer[0]!=0xA5||buffer[1]!=0x5A)
	{
		return 0;
	}
    //检查版本号
    	if(buffer[2]!=0x03)
	{
		return 0;
	}

    //获取LEN，检查帧长度及LEN是否超过64
	uint8_t len =buffer[5];
	if(len>64)
	{
		return 0;
	}
	if(rx_len!=len+8)
	{
		return 0;
	}
    //还原收到的CRC
	uint16_t read_crc=buffer[6+len]+buffer[7+len]*256;
    //计算CRC并比较
	if(read_crc!=crc16(&buffer[2],4+len))
	{
		return 0;
	}
    return 1;
}

//处理缓冲区
size_t process_buffer(uint8_t *buffer, size_t used,uint8_t *reply ,size_t *reply_len)
{
    while(used>=2)
    {
	//检查同步字
    	if(buffer[0]!=0xa5||buffer[1]!=0x5a)
	{
		//错误针头
		memmove(buffer,buffer+1,used-1);
		used--;
		continue;
	}
	//判断len
	if(used<6)
	{	
		//半帧
		break;
	}

	uint8_t len=buffer[5];
	if(len>64)
	{
		//错误针头
		memmove(buffer, buffer+1, used-1);
    		used--;
    		continue;
	}
	if(used<len+8)
	{
		//半帧
		break;
	}
	if(parse_frame(buffer,len+8))
	{
		if(*reply_len == 0)
		{
    			memcpy(reply, buffer,len+8);
   			*reply_len = len+8;
		}
		memmove(buffer,buffer+len+8,used-len-8);
		used-=(len+8);
		continue;
	}
	else
	{
		//效验失败，错误帧头
		memmove(buffer,buffer+1,used-1);
                used--;
		continue;
	}
	
    }

    return used;
}
//读取铭牌
int parse_nameplate(uint8_t *reply, size_t reply_len, Nameplate *info)
{
    if(reply_len != 28)
    {
       return 0;
    }
    if(reply[3] != 0x81 || reply[5] != 20)
    { 
	  return 0;
    }
    memcpy(&info->map_id, reply+6, 2);
    memcpy(&info->angle[0], reply+8, 4);
    memcpy(&info->angle[1], reply+12, 4);
    memcpy(&info->angle[2], reply+16, 4);
    memcpy(&info->speed, reply+20, 4);
    memcpy(&info->threshold, reply+24, 2);
    return 1;
}
//侧头取样
void parse_sample(uint8_t *reply, Sample *s)
{
    memcpy(&s->sample_id, reply+6, 2);
    memcpy(&s->actual_angle, reply+8, 4);
    memcpy(&s->target_angle, reply+12, 4);
    memcpy(&s->light[0], reply+16, 2);
    memcpy(&s->light[1], reply+18, 2);
    memcpy(&s->light[2], reply+20, 2);
    s->moving = reply[22];
    s->repair_points = reply[23];
}
