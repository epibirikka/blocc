#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "reader.h"

int main(int arglength, char** argv)
{
	BloccReader reader = blocc_read_file("test.sb3");
	blocc_finish_read(&reader);

	return 0;
}
