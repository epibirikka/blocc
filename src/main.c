#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "project.h"
#include "reader.h"
#include "variable.h"

int main(int arglength, char** argv)
{
	BloccReader reader = blocc_read_file("Angry Birds.sb3");
	Project* project = blocc_project_parse(&reader);

	blocc_finish_read(&reader);



	return 0;
}
