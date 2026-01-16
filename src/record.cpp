#include <string>
#include <sstream>
#include <cstring>
#include <memory>
#include "record.hpp"

#include <iostream>

using namespace std;

Record::Record() {
	date = make_unique<string>();
	address = make_unique<string>();
	protocol = make_unique<string>();
	port = make_unique<unsigned>();
}

bool Record::parse(const char *src) const {
	if(strstr(src, "=TCP") == nullptr && strstr(src, "=UDP") == nullptr) {
		/*
			It's probably this:

			2025-01-18T10:31:46.745703-05:00 server kernel: IPTables Packet Dropped:
			IN=enp9s0 OUT= MAC=00:e0:4c:69:23:52:00:17:10:96:2e:10:86:dd SRC=2001:0470:02cc:0001:2876:49e5:7f3b:43b2
			DST=2604:2000:dfc0:0017:1c64:db08:cff5:0acb LEN=100 TC=0 HOPLIMIT=241 FLOWLBL=0 PROTO=47
		*/
		return false;
	}

	istringstream stream(src);
	string token;

	int matches = 0;
	bool first = true;

	while (std::getline(stream, token, ' ')) {
		if (first) {
			date = std::make_unique<std::string>(token);
			first = false;
		} else if (token.starts_with("PROTO=")) {
			protocol = std::make_unique<std::string>(token.substr(6));
			matches++;
		} else if (token.starts_with("DPT=")) {
			unsigned p = std::stoul(token.substr(4));
			port = std::make_unique<unsigned>(p);
			matches++;
		} else if (token.starts_with("SRC=")) {
			address = std::make_unique<std::string>(token.substr(4));
			matches++;
		}
	}

	return matches == 3;
}

string *Record::getDate() const { return date.get(); }
string *Record::getAddress() const { return address.get(); }
string *Record::getProtocol() const { return protocol.get(); }
unsigned *Record::getPort() const { return port.get(); }
