CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
TARGET   = allocator
SRCS     = main.cpp allocator.cpp benchmark.cpp
OBJS     = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)
	@echo "Build successful! Run with: ./allocator"

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	del -f $(OBJS) $(TARGET).exe 2>nul || rm -f $(OBJS) $(TARGET)

.PHONY: all clean
