#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <chrono>
#include <thread>
#include <ctime>
#include <iomanip>
#include <climits>
#include "sys/stat.h"
#include "unistd.h"

#include "record.hpp"
#include "kafka_libs.hpp"

#define LOG_FILE "/var/log/syslog"
using namespace std;

const int BUFFSIZE = 4096;

int main() {
	fstream fis;
	fis.open(LOG_FILE, fstream::in);

	fis.seekg(0, fis.end);

	struct stat file_stat;
	stat(LOG_FILE, &file_stat);
	ino_t current_inode = file_stat.st_ino;
	dev_t current_dev = file_stat.st_dev;

	char *buffer = new char[BUFFSIZE];
	char *json = new char[1024];
	char *hostname = new char[HOST_NAME_MAX + 1];

	if(gethostname(hostname, HOST_NAME_MAX) != 0) {
		cerr << "Could not determine hostname" << endl;
		return 1;
	}

	KafkaLibs kafka;
	kafka.connect_to_kafka();
	char topic[] = "serverless-topic";

	Record record;

	while(true) {
		fis.getline(buffer, BUFFSIZE);

		if(fis.eof()) {

			struct stat new_stat;
			if (stat(LOG_FILE, &new_stat) == 0) {
				if (new_stat.st_ino != current_inode || new_stat.st_dev != current_dev) {
					// File has been rotated or replaced!
					cout << "Detected log rotation!!!" << endl;
					fis.close();
					cout << "Waiting for new file ..." << endl;
					this_thread::sleep_for(chrono::seconds(30));
					cout << "Resumed" << endl;
					fis.open(LOG_FILE, fstream::in);
			
					current_inode = new_stat.st_ino;
					current_dev = new_stat.st_dev;
				}
			}

			fis.clear();
			this_thread::sleep_for(chrono::seconds(5));
		} else if(fis.gcount() > 0) {
			if(record.parse(buffer)) {
				sprintf(json, R"({"hostname":"%s","date":"%s","address":"%s","protocol":"%s","port":%i})",
					hostname, record.getDate()->c_str(), record.getAddress()->c_str(), record.getProtocol()->c_str(), *record.getPort());
				kafka.send_message(topic, (void *) json, strlen(json));
			}
		}
	}

	fis.close();
	delete buffer;
	delete json;
	delete hostname;
	return 0;
}
