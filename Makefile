.PHONY: test test_mpu test_bmp clean

test_mpu:
	gcc -Wall -Werror -o mpu6050_i2c/test_runner mpu6050_i2c/test/test_sensor_math.c mpu6050_i2c/main/sensor_math.c -lm
	./mpu6050_i2c/test_runner

test_bmp:
	gcc -Wall -Werror -o bmp280_spi/test_runner bmp280_spi/tests/test.c bmp280_spi/main/sensor_math.c -lm
	./bmp280_spi/test_runner

test: test_mpu test_bmp

clean:
	rm -f mpu6050_i2c/test_runner bmp280_spi/test_runner