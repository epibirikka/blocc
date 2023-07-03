INCLUDE_JSON_C=`pkg-config --cflags json-c`
LIB_JSON_C=`pkg-config --libs json-c`

INCLUDE_ZIP=`pkg-config --cflags libzip`
LIB_ZIP=`pkg-config --libs libzip`

all:
	make compile
	make run
compile:
	clang -c src/main.c -o build/main.o -I/src
	clang -c src/reader.c -o build/reader.o -I/src
	clang build/*.o -o build/main $(LIB_JSON) $(INCLUDE_JSON) $(LIB_ZIP) $(INCLUDE_ZIP)
run:
	./build/main
