INCLUDE_JSON_C=`pkg-config --cflags json-c`
LIB_JSON_C=`pkg-config --libs json-c`

INCLUDE_ZIP=`pkg-config --cflags libzip`
LIB_ZIP=`pkg-config --libs libzip`

SOURCE_COMPILE_ARGS=-Isrc/ -std=c99
all:
	make compile
	make run
compile: SHELL:=/bin/bash
compile:
	clang -c src/main.c -o "build/main.o" $(SOURCE_COMPILE_ARGS)
	clang -c src/project.c -o "build/project.o" $(SOURCE_COMPILE_ARGS)
	clang -c src/reader.c -o "build/reader.o" $(SOURCE_COMPILE_ARGS)
	clang -c src/sprite.c -o "build/sprite.o" $(SOURCE_COMPILE_ARGS)
	clang -c src/variable.c -o "build/variable.o" $(SOURCE_COMPILE_ARGS)

	clang build/*.o -o build/main $(LIB_JSON_C) $(INCLUDE_JSON_C) $(LIB_ZIP) $(INCLUDE_ZIP)
run:
	./build/main
