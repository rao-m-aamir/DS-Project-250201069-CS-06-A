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

build/marginpulse: $(SRCS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(SRCS) -o build/marginpulse

test: $(TEST_SRCS)
	mkdir -p build
	$(CXX) $(CXXFLAGS) $(TEST_SRCS) -o build/test_stores
	./build/test_stores

clean:
	rm -rf build
