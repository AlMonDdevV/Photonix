CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2
LDFLAGS = -lglfw -lGL

TARGET = photonix
SRC = app.c++

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f $(TARGET)

re: clean all

.PHONY: all clean re
