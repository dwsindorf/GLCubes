#################
# MarchingCubes OpenGL Project Makefile for Cygwin
# Based on working wxgears configuration
#################
MAKEFILE       = Makefile
SHELL          = /bin/sh

#################
# Compiler parameters
#################
CC            = g++
PROGRAM       = MarchingCubesGL
OPTLVL        = -g

# Source files
CFILES = src/MarchingCubesApp.cpp
OBJS          = $(CFILES = src/MarchingCubesApp.cpp

# Defines - matching working wxgears configuration
DEFINES       = -DWXWIN -DGLEW_STATIC -w -Wall -Wno-non-virtual-dtor -fno-strict-aliasing

# Compiler flags
CFLAGS        = $(OPTLVL) $(DEFINES) -I./-Isrc/

# Libraries - let wx-config handle the complexity
LIBS          = `wx-config --libs --gl_libs`

#################
# Suffix rules
#################
.SUFFIXES:
.SUFFIXES: .cpp .o

#################
# Build targets
#################
all: $(OBJS) program

program: $(OBJS)
	$(CC) $(CFLAGS) -o $(PROGRAM) $(OBJS) $(LIBS)
	@echo "######## Build Complete ##########"

$(OBJS): src/%.o: src/%.cpp
	$(CC) $(CFLAGS) `wx-config --cxxflags` -c -o $@ $<

test: $(PROGRAM)
	./$(PROGRAM)

clean:
	rm -f *.o $(PROGRAM) $(PROGRAM).exe

install: $(PROGRAM)
	@echo "Installing $(PROGRAM)..."
	cp $(PROGRAM) /usr/local/bin/

showenv:
	@echo "Compiler:     $(CC)"
	@echo "Program:      $(PROGRAM)"
	@echo "CFLAGS:       $(CFLAGS)"
	@echo "LIBS:         $(LIBS)"
	@echo "WX_CONFIG:    `wx-config --version`"
	@echo "WX CXXFLAGS:  `wx-config --cxxflags`"
	@echo "WX LIBS:      `wx-config --libs --gl_libs`"

help:
	@echo "Available targets:"
	@echo "  all     - Build the program"
	@echo "  program - Build the program"
	@echo "  clean   - Remove object files and executable"
	@echo "  test    - Run the program"
	@echo "  showenv - Show build environment"
	@echo "  help    - Show this help"

#################
# Dependencies
#################
src/MarchingCubesApp.o: src/MarchingCubesApp.cpp src/MarchingCubesApp.h

.PHONY: all program clean test install showenv help

run:;         ./MarchingCubesGL.exe
