CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -I.
LDFLAGS =

SRCS = main.cc ProbabilityCalculator.cc ProbabilityCalculatorPush.cc 
OBJS = $(SRCS:.cc=.o)
TARGET = main
TEST_SRCS = ProbabilityCalculator.cc ProbabilityCalculatorTest.cc
TEST_TARGET = test
TEST_OBJS = $(TEST_SRCS:.cc=.o)


.PHONY: all clean run

test: $(TEST_TARGET)

$(TEST_TARGET): $(TEST_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(TEST_OBJS) $(LDFLAGS)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS) $(LDFLAGS)

%.o: %.cc
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	./$(TARGET)
