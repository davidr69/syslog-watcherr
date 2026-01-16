#pragma once
#include "librdkafka/rdkafka.h"

class KafkaLibs {
		rd_kafka_conf_t *kafka_conf{};
		static void on_delivery(rd_kafka_t *rk, const rd_kafka_message_t *rkmessage, void *opaque);
		void init_rd_kafka();
		rd_kafka_t *producer_handle{};
		char errstr[512]{};
	public:
		KafkaLibs();
		~KafkaLibs();
		int connect_to_kafka();
		void send_message(const char *topic, void *payload, int payload_len/*, char *key, int key_len*/);
};
