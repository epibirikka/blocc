INCLUDE_JSON_C=`pkg-config --cflags json-c`
LIB_JSON_C=`pkg-config --libs json-c`

INCLUDE_ZIP=`pkg-config --cflags libzip`
LIB_ZIP=`pkg-config --libs libzip`

LINK_ARGS=$(LIB_JSON_C) $(INCLUDE_JSON_C) $(LIB_ZIP) $(INCLUDE_ZIP)

SOURCE_COMPILE_ARGS=-Iinclude/ -Isrc/ -D PORT_UNIX=1

SOURCE_COMPILE_ARGS += -g -O0

COMPILER=clang

# linux stuff
LINK_ARGS += -lX11 -lGL -lGLU -lm -lglfw

all:
	make compile
	make run
compile: SHELL:=/bin/bash
compile:
	$(COMPILER) -c src/glad.c -o "build/glad.o" $(SOURCE_COMPILE_ARGS)

	$(COMPILER) -c src/main.c -o "build/main.o" $(SOURCE_COMPILE_ARGS)
	$(COMPILER) -c src/data.c -o "build/data.o" $(SOURCE_COMPILE_ARGS)
	$(COMPILER) -c src/project.c -o "build/project.o" $(SOURCE_COMPILE_ARGS)
	$(COMPILER) -c src/thread.c -o "build/thread.o" $(SOURCE_COMPILE_ARGS)
	$(COMPILER) -c src/code.c -o "build/code.o" $(SOURCE_COMPILE_ARGS)
	$(COMPILER) -c src/reader.c -o "build/reader.o" $(SOURCE_COMPILE_ARGS)
	$(COMPILER) -c src/sprite.c -o "build/sprite.o" $(SOURCE_COMPILE_ARGS)
	$(COMPILER) -c src/shader.c -o "build/shader.o" $(SOURCE_COMPILE_ARGS)
	$(COMPILER) -c src/render.c -o "build/render.o" $(SOURCE_COMPILE_ARGS)

	$(COMPILER) -c src/variable.c -o "build/variable.o" $(SOURCE_COMPILE_ARGS)

	$(COMPILER) build/*.o -o build/main $(LINK_ARGS)
run:
	@ clear
	@ echo "Running ./build/main"
	@ echo ""
	./build/main testme.sb3
gdb:
	@ gdb --args build/main testme.sb3
clean:
	rm build/*
