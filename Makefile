CXXFLAGS = -Wall -Wextra -pedantic -std=c++17 -O2

polyline-thin: thin.cpp telemetry.hpp simplify.hpp
	$(CXX) $(CXXFLAGS) $< -o $@

check: test.cpp simplify.hpp
	$(CXX) $(CXXFLAGS) $< -o $@

.PHONY: test demo
test: check polyline-thin
	./check
	python3 test_tracks.py

demo: polyline-thin
	python3 playback.py
