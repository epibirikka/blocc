#pragma once

#include <stdio.h>
#include <zip.h>

typedef struct {
	int failed;
	zip_t* main_zip;
	char* json_contents;
} BloccReader;

BloccReader blocc_read_file(const char* filename);
int blocc_finish_read(BloccReader* reader);
