CC ?= gcc
CFLAGS = -std=c99 -Wall -Wextra -Wconversion -Werror -Isrc
SRC = src/temp_sensor.c test/test_temp_sensor.c

.PHONY: test coverage clean

test:
	$(CC) $(CFLAGS) $(SRC) -o run_tests
	./run_tests

coverage: clean
	mkdir -p build
	$(CC) $(CFLAGS) --coverage -c src/temp_sensor.c -o build/temp_sensor.o
	$(CC) $(CFLAGS) --coverage test/test_temp_sensor.c build/temp_sensor.o -o build/run_tests
	./build/run_tests
	gcov -b -o build src/temp_sensor.c

clean:
	rm -rf build run_tests run_tests.exe *.gcov *.gcda *.gcno
