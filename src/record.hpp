#pragma once
#include <string>
#include <memory>

using namespace std;

class Record {
		mutable unique_ptr<string> date;
		mutable unique_ptr<string> address;
		mutable unique_ptr<string> protocol;
		mutable unique_ptr<unsigned> port;

    public:
        Record();
        ~Record() = default;
        bool parse(const char *src) const;
		[[nodiscard]] string *getDate() const;
		[[nodiscard]] string *getAddress() const;
		[[nodiscard]] string *getProtocol() const;
		[[nodiscard]] unsigned *getPort() const;
};
