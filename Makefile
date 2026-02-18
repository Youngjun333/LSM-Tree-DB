CXX      = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -Wpedantic -O2 -g \
           -D_GNU_SOURCE -D_FILE_OFFSET_BITS=64 \
           -march=native -fno-strict-aliasing
LDFLAGS  = -lpthread

INCLUDES = -I.
TARGET   = liblsmengine.a
CLI      = lsmdb

ALL_CPP  = $(wildcard *.cpp)
SRCS     = $(filter-out main.cpp test_core.cpp test_alloc.cpp bench_engine.cpp,$(ALL_CPP))
OBJS     = $(SRCS:.cpp=.o)
TEST_BINS = test_core test_alloc

.PHONY: all clean test bench

all: $(TARGET) $(CLI)

$(CLI): main.cpp $(TARGET)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< -L. -llsmengine $(LDFLAGS) -o $@

$(TARGET): $(OBJS)
	ar rcs $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

test: $(TARGET) $(TEST_BINS)
	@for t in $(TEST_BINS); do echo "=== $$t ==="; ./$$t; done

test_core: test_core.cpp $(TARGET)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< -L. -llsmengine $(LDFLAGS) -o $@

test_alloc: test_alloc.cpp $(TARGET)
	$(CXX) $(CXXFLAGS) $(INCLUDES) $< -L. -llsmengine $(LDFLAGS) -o $@

bench: $(TARGET)
	$(CXX) $(CXXFLAGS) $(INCLUDES) bench_engine.cpp -L. -llsmengine $(LDFLAGS) -o bench_engine
	./bench_engine

clean:
	rm -f $(OBJS) $(TARGET) $(CLI) $(TEST_BINS) bench_engine
