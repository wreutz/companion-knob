CXXFLAGS ?= -std=c++17 -Wall -Wextra -Werror -O1

test: build/knob_logic_test
	./build/knob_logic_test

build/knob_logic_test: test/knob_logic_test.cpp firmware/companion-knob/knob_logic.h
	mkdir -p build
	$(CXX) $(CXXFLAGS) -o $@ test/knob_logic_test.cpp

clean:
	rm -rf build

.PHONY: test clean
