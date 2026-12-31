CXX ?= g++
CXXFLAGS ?= -O3 -march=native
PREFIX ?= /usr/local

genus-solver: main.cpp solver.hpp rope.hpp fine.hpp stretch.hpp video.hpp browser.hpp files.inc font.h
	$(CXX) $(CXXFLAGS) -std=c++17 -pthread -o $@ main.cpp -lX11

install: genus-solver
	install -Dm755 genus-solver $(DESTDIR)$(PREFIX)/bin/genus-solver

clean:
	rm -f genus-solver

.PHONY: install clean
