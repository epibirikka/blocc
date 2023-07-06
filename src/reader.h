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
char* blocc_read_file_contents(zip_t* zipper, char* name, unsigned long* content_size);
