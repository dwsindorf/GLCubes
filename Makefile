#################
# MarchingCubes OpenGL Project Makefile
# Updated for MarchingCubes integration
#################
MAKEFILE       = Makefile
SHELL          = /bin/sh

#################
# Compiler parameters
#################
CC            = g++
PROGRAM       = MarchingCubesGL
OPTLVL        = -O3

# Source files (in src directory, objects in current directory)
SRCDIR        = src
#CFILES        = MarchingCubesApp.cpp MarchingCubes.cpp CubeTables.cpp PerlinNoise.cpp GLShaders.cpp
CFILES        = MarchingCubesApp.cpp MarchingCubes.cpp CubeTables.cpp PerlinNoise.cpp GLShaders.cpp glew.cpp
SOURCES       = $(addprefix $(SRCDIR)/, $(CFILES))
OBJECTS       = $(CFILES:%.cpp=%.o)

# Defines - matching working wxgears configuration
DEFINES       = -DWXWIN -DGLEW_STATIC -DGLUE -w -Wall -Wno-non-virtual-dtor -fno-strict-aliasing -fpermissive

# Compiler flags (include both current and src directories)
#CFLAGS        = $(OPTLVL) $(DEFINES) -I./ -I$(SRCDIR)/

# Libraries - let wx-config handle the complexity
#LIBS          = `wx-config --libs --gl_libs`

CFLAGS = $(OPTLVL) $(DEFINES) -I./ -I$(SRCDIR)/ -fopenmp 
#LIBS = `wx-config --libs --gl_libs` -lglew32 -lopengl32 -lglu32 -lgomp
#LIBS = -lglew32 -lopengl32 -lglu32 `wx-config --libs --gl_libs` -lgomp
LIBS = -lglew32 -lopengl32 -lglu32 `wx-config --libs --gl_libs` -lgomp
#################
# Build targets
#################
build: $(OBJECTS) program

program: $(OBJECTS)
	$(CC) $(CFLAGS) -o $(PROGRAM) $(OBJECTS) $(LIBS) 
	@echo "######## Build Complete ##########"

# Compile rule: create .o files in current directory from .cpp files in src/
%.o: $(SRCDIR)/%.cpp
	$(CC) $(CFLAGS) `wx-config --cxxflags` -c -o $@ $<

run: $(PROGRAM)
	./$(PROGRAM).exe

clean:
	rm -f *.o $(PROGRAM) $(PROGRAM).exe
	rm -rf build/ output/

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
MarchingCubesApp.o: $(SRCDIR)/MarchingCubesApp.cpp $(SRCDIR)/MarchingCubesApp.h $(SRCDIR)/MarchingCubes.h $(SRCDIR)/PerlinNoise.h
MarchingCubes.o: $(SRCDIR)/MarchingCubes.cpp $(SRCDIR)/MarchingCubes.h $(SRCDIR)/Vector3.h $(SRCDIR)/PerlinNoise.h
CubeTables.o: $(SRCDIR)/CubeTables.cpp $(SRCDIR)/MarchingCubes.h
PerlinNoise.o: $(SRCDIR)/PerlinNoise.cpp $(SRCDIR)/PerlinNoise.h
glew.o: $(SRCDIR)/glew.cpp
GLShaders.o: $(SRCDIR)/GLShaders.cpp $(SRCDIR)/GLShaders.h

.PHONY: build clean run showenv help