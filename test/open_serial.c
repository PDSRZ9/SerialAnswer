#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
int open_serial(char *port);

int main()
{
	char port[]="/dev/pts/2";
	int fd=open_serial(port);
	if(fd==-1)
	{
		return 1;
	}
	printf("success,fd=%d\n",fd);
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
