CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -O2 -Iinclude

build/shipment_queue: src/main.cpp include/*.hpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) src/main.cpp -o $@

run: build/shipment_queue
	./build/shipment_queue data/practice-data.csv output/sorted_shipments.csv

test: build/shipment_queue
	bash tests/run_tests.sh

clean:
	rm -rf build tests/out tests/logs
