#################
# MarchingCubes OpenGL Project Makefile
# Fixed for src/ directory structure
#################
MAKEFILE       = Makefile
SHELL          = /bin/sh

#################
# Compiler parameters
#################
CC            = g++
PROGRAM       = MarchingCubesGL
OPTLVL        = -g

# Source files (in src directory, objects in current directory)
SRCDIR        = src
CFILES        = MarchingCubesApp.cpp
SOURCES       = $(addprefix $(SRCDIR)/, $(CFILES))
OBJECTS       = $(CFILES:%.cpp=%.o)

# Defines - matching working wxgears configuration
DEFINES       = -DWXWIN -DGLEW_STATIC -w -Wall -Wno-non-virtual-dtor -fno-strict-aliasing

# Compiler flags (include both current and src directories)
CFLAGS        = $(OPTLVL) $(DEFINES) -I./ -I$(SRCDIR)/

# Libraries - let wx-config handle the complexity
LIBS          = `wx-config --libs --gl_libs`

#################
# Build targets
#################
all: $(OBJECTS) program

program: $(OBJECTS)
	$(CC) $(CFLAGS) -o $(PROGRAM) $(OBJECTS) $(LIBS)
	@echo "######## Build Complete ##########"

# Compile rule: create .o files in current directory from .cpp files in src/
%.o: $(SRCDIR)/%.cpp
	$(CC) $(CFLAGS) `wx-config --cxxflags` -c -o $@ $<

test: $(PROGRAM)
	./$(PROGRAM)

clean:
	rm -f *.o $(PROGRAM) $(PROGRAM).exe
	rm -rf build/

install: $(PROGRAM)
	@echo "Installing $(PROGRAM)..."
	cp $(PROGRAM) /usr/local/bin/

showenv:
	@echo "Compiler:     $(CC)"
	@echo "Program:      $(PROGRAM)"
	@echo "Source Dir:   $(SRCDIR)"
	@echo "Sources:      $(SOURCES)"
	@echo "Objects:      $(OBJECTS)"
	@echo "CFLAGS:       $(CFLAGS)"
	@echo "LIBS:         $(LIBS)"
	@echo "WX_CONFIG:    `wx-config --version`"
	@echo "WX CXXFLAGS:  `wx-config --cxxflags`"
	@echo "WX LIBS:      `wx-config --libs --gl_libs`"

help:
	@echo "Available targets:"
	@echo "  build   - Build the program"
	@echo "  clean   - Remove object files and executable"
	@echo "  run     - Run the program"
	@echo "  showenv - Show build environment"
	@echo "  help    - Show this help"

#################
# Dependencies - objects in current dir, sources in src/
#################
MarchingCubesApp.o: $(SRCDIR)/MarchingCubesApp.cpp $(SRCDIR)/MarchingCubesApp.h

.PHONY: all program clean test install showenv help

run:;         ./MarchingCubesGL.exe