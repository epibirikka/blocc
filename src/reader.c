#include "reader.h"
#include "json-c/json.h"
#include <stdio.h>
#include <zip.h>

struct zip_stat get_file_stat(zip_t* zipper, char* name)
{
	struct zip_stat st; // but why though
	zip_stat_init(&st);
	zip_stat(zipper, name, 0, &st);
	return st;
}

char* blocc_read_file_contents(zip_t* zipper, char* name, unsigned long *content_size)
{
	printf("[zipper] reading %s\n", name);

	if (zip_name_locate(zipper, name, ZIP_FL_NOCASE) == -1)
	{
		return malloc(1);
	}

	struct zip_stat st = get_file_stat(zipper, name);

	if (st.size <= 0)
	{
		return malloc(1);
	}

	char* json_contents = (char*)malloc(sizeof(char) * st.size);

	if (content_size != NULL)
	{
		*content_size = st.size;
	}

	struct zip_file *file = zip_fopen(zipper, name, 0);
	zip_fread(file, json_contents, sizeof(json_contents));
	zip_fclose(file);

	printf("%s\n", json_contents);

	return json_contents;
}

BloccReader blocc_read_file(const char* filename)
{
	int errorp;

	BloccReader reader = {};

	reader.main_zip = zip_open(filename, 0, &errorp);

	if (reader.main_zip == NULL)
	{
		reader.failed = 1;
		perror("failed to read sb3 file");
		return reader;
	}

	char* json_contents = blocc_read_file_contents(reader.main_zip, "project.json", NULL);
	reader.json_contents = json_contents;
	
	return reader;
}

int blocc_finish_read(BloccReader* reader)
{
	free(reader->json_contents);

	if (reader->main_zip != NULL)
		zip_close(reader->main_zip);
	

	return 1;
}
