#include <iostream>
#include <unistd.h>  // gethostname
#include <cerrno>    // errno
#include <cstring>   // strerror
#include <string>
#include "librdkafka/rdkafka.h"

#include "kafka_libs.hpp"

KafkaLibs::KafkaLibs() = default;

KafkaLibs::~KafkaLibs() {
	if (producer_handle) {
		rd_kafka_flush(producer_handle, 5000);  // Ensure all messages are sent
		rd_kafka_destroy(producer_handle);
	}
}

void KafkaLibs::on_delivery(rd_kafka_t *rk, const rd_kafka_message_t *rkmessage, void *opaque) {
	if (rkmessage->err) {
		std::cerr << "%% Message delivery failed: " << rd_kafka_message_errstr(rkmessage) << std::endl;
	} else {
		std::cout << "%% Deliverd: partion=" << rkmessage->partition << ", offset=" << rkmessage->offset << std::endl;
	}
}

void KafkaLibs::init_rd_kafka() {
	kafka_conf = rd_kafka_conf_new();
	rd_kafka_conf_set_dr_msg_cb(kafka_conf, on_delivery);
}

int KafkaLibs::connect_to_kafka() {
	init_rd_kafka();

	char hostname[128];

	if (gethostname(hostname, sizeof(hostname))) {
		std::cerr << "%% Failed to lookup hostname" << std::endl;
		return -1;
	}

	if (rd_kafka_conf_set(kafka_conf, "client.id", hostname, errstr, sizeof(errstr)) != RD_KAFKA_CONF_OK) {
		std::cerr << "%% " << errstr << std::endl;
		return -1;
	}

	if (rd_kafka_conf_set(kafka_conf, "bootstrap.servers", "kafka.lavacro.net:9092", errstr, sizeof(errstr)) != RD_KAFKA_CONF_OK) {
		std::cerr << "%% " << errstr << std::endl;
		return -1;
	}

	/* Create Kafka producer handle */
	if (!(producer_handle = rd_kafka_new(RD_KAFKA_PRODUCER, kafka_conf, errstr, sizeof(errstr)))) {
		std::cerr << "%% Failed to create new producer: " << errstr << std::endl;
		return -1;
	}

	std::cout << "I think I connected to Kafka" << std::endl;
	return 0;
}

void KafkaLibs::send_message(const char *topic, void *payload, const int payload_len) {
	rd_kafka_topic_conf_t *topic_conf = rd_kafka_topic_conf_new();

	if (rd_kafka_topic_conf_set(topic_conf, "acks", "all", errstr, sizeof(errstr)) != RD_KAFKA_CONF_OK) {
		std::cerr << "%% " << errstr << std::endl;
		return;
	}

	rd_kafka_headers_t *headers = rd_kafka_headers_new(1);  // Allocate space for at least 1 header
	rd_kafka_header_add(headers, "serverless-app-name", -1, "syslog-watcher", strlen("syslog-watcher"));

	if (rd_kafka_producev(
			producer_handle,
			RD_KAFKA_V_TOPIC(topic),
			RD_KAFKA_V_PARTITION(RD_KAFKA_PARTITION_UA),
			RD_KAFKA_V_MSGFLAGS(RD_KAFKA_MSG_F_COPY),
			RD_KAFKA_V_VALUE(payload, payload_len),
			//RD_KAFKA_V_KEY(key, key_len),
			RD_KAFKA_V_HEADERS(headers),  // Attach headers here
			RD_KAFKA_V_END) == -1) {
		std::cerr << "%% Failed to produce to topic " << topic << ": "
			<< rd_kafka_err2str(rd_kafka_last_error()) << std::endl;
		rd_kafka_headers_destroy(headers);
	} else {
		rd_kafka_flush(producer_handle, 10);
	}

	rd_kafka_topic_conf_destroy(topic_conf);  // Add this after produce
}
