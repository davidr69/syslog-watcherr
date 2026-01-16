all: build/kafka_libs.o build/record.o src/watch_syslog.cpp
	g++ -O3 -std=c++20 build/record.o build/kafka_libs.o src/watch_syslog.cpp -o watch_syslog -lrdkafka
	strip watch_syslog

build/record.o: src/record.cpp
	g++ -O3 -std=c++20 -c src/record.cpp -o build/record.o

build/kafka_libs.o: src/kafka_libs.cpp
	g++ -O3 -std=c++20 -c src/kafka_libs.cpp -o build/kafka_libs.o

clean:
	if [ -f watch_syslog ] ; then rm watch_syslog; fi
	if [ -f build/record.o ] ; then rm build/record.o; fi
	if [ -f build/kafka_libs.o ]; then rm build/kafka_libs.o; fi
