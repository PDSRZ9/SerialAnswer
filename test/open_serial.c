#include <termios.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
int open_serial(char *port);
int configure_serial(int fd);

int main()
{
	char port[]="/dev/pts/3";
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
	printf("串口配置成功!\n");
	close(fd);
	return 0;
}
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
int configure_serial(int fd)
{
    struct termios tty;

    // 1. 获取当前配置
    if(tcgetattr(fd, &tty) == -1)
    {
        perror("tcgetattr");
        return -1;
    }

    // 2. 设置原始模式
    cfmakeraw(&tty);

    // 3. 设置波特率
    cfsetispeed(&tty, B115200);
    cfsetospeed(&tty, B115200);

    // 4. 设置8N1，无流控
    tty.c_cflag &= ~(CSIZE | PARENB | CSTOPB | CRTSCTS);
    tty.c_cflag |= CS8 | CLOCAL | CREAD;

    tty.c_iflag &= ~(IXON | IXOFF | IXANY);

    // 5. 设置读取超时
    tty.c_cc[VMIN] = 0;
    tty.c_cc[VTIME] = 10;

    // 6. 应用配置
    if(tcsetattr(fd, TCSANOW, &tty) == -1)
    {
        perror("tcsetattr");
        return -1;
    }

    return 0;
}
