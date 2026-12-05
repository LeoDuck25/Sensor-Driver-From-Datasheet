.PHONY: test clean
test:
	gcc -Wall -Werror -o test_runner tests/test.c main/sensor_math.c -lm 
	./test_runner
clean:
	rm -f test_runner
