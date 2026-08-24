#include <string.h>
#include <stdint.h>

uint16_t findArg(int argc, char **argv, const char *arg)
{
	for (int i = 1; i<argc; ++i)
		if (strstr(argv[i], arg)==argv[i])
			return i;
	return 0;
}

uint8_t containsArg(int argc, char **argv, const char *arg)
{
	return findArg(argc, argv, arg)!=0;
}

char *getPath(int argc, char **argv)
{
	for (int i = 1; i<argc; ++i)
		if (argv[i][0]!='-')
			return argv[i];
	return 0;
}
