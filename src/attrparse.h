#ifndef ATTRPARSE_H
#define ATTRPARSE_H

#include <stdint.h>

uint16_t findArg(int argc, char **argv, const char *arg);
uint8_t containsArg(int argc, char **argv, const char *arg);
char *getPath(int argc, char **argv);

#endif
