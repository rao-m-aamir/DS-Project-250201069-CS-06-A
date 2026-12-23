CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Iinclude

SRCS = src/main.cpp \
       src/CSVLoader.cpp \
       src/DynamicArrayStore.cpp \
       src/AVLTreeStore.cpp \
       src/HashTableStore.cpp \
       src/Benchmark.cpp

TEST_SRCS = tests/test_stores.cpp \
            src/CSVLoader.cpp \
            src/DynamicArrayStore.cpp \
            src/AVLTreeStore.cpp \
            src/HashTableStore.cpp

all: build/marginpulse

# raylib dashboard. Needs raylib installed. On Linux use:
#   RAYLIB_LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
GUI_SRCS = gui/Dashboard.cpp gui/Widgets.cpp \
           src/CSVLoader.cpp src/DynamicArrayStore.cpp src/AVLTreeStore.cpp \
           src/HashTableStore.cpp src/Benchmark.cpp
RAYLIB_LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm

.PHONY: gui
gui: $(GUI_SRCS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(GUI_SRCS) -o build/dashboard $(RAYLIB_LIBS)

build/marginpulse: $(SRCS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRCS) -o build/marginpulse

test: $(TEST_SRCS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(TEST_SRCS) -o build/test_stores
	./build/test_stores

clean:
	rm -rf build
