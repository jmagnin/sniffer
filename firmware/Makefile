# SPDX-License-Identifier: MIT
# Host tests for the portable core. No hardware, no PlatformIO needed.
CXX ?= c++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -Werror -O1 -fsanitize=address,undefined -g

build/test_core: test/test_core.cpp $(wildcard core/include/sniffer/*.h)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -Icore/include test/test_core.cpp -o $@

.PHONY: test clean
test: build/test_core
	./build/test_core

clean:
	rm -rf build
