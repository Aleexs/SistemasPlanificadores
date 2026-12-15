CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -pthread -Iinclude -Iplanificadores -MMD -MP
TARGET := simulador

SRCS := main.cpp \
    $(wildcard src/*.cpp) \
    $(wildcard planificadores/*.cpp)

OBJS := $(SRCS:.cpp=.o)

DEPS := $(OBJS:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)

-include $(DEPS)

.PHONY: all clean