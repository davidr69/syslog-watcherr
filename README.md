# syslog watcher

This application "tails" the syslog and finds iptables entries but only for the current date. It then publishes a Kafka message with the following information:

```json
{
    "hostname":"server",
    "date":"2024-11-15T22:47:06.612606-05:00",
    "address":"8.221.136.154",
    "protocol":"TCP",
    "port":3050
}
```

A consumer can then process the data as it sees fit. The expectation is that the consumer will attempt to resolve the address and persist it in a database or send it to Google Cloud Logging or similar. It can even expose Prometheus counters, if desired. The functionality and implementation is completely independent and decoupled from this producer.

## Design decisions

Why C/C++? In Java, once a file stream is consumed, you cannot continue reading from it. Attempting the same in Python was equally fruitless. In C and C++, however, that is not the case. Using low-level descriptors in C, we can continue to issue read requests despite getting 0 byte responses. As the file is appended, the read operation will return the new data.

Similarly, in C++, an EOF flag is raised when the stream in consumed, but we can simply reset the EOF flag and continue attempting to read.

Unlike descriptors for sockets, file descriptors will not block on `select` statements, meaning that we need to perform some type of polling.

## How to build

Development was done on an Ubuntu-based client (Linux Mint) and deployed on Ubuntu Server. For those systems, development requires the following:

```console
$ apt install librdkafka-dev
```

To run, only `librdkafka1` is required. Although this is a C++ application, the `librdkafka++1` library is not required as a custom C++ class was written to wrap the C libraries.

Building is simply done by running `make`:

```console
$ make
```

The `Makefile` will take care of compiling all the files. The obvious requirement is that a GNU C++ compiler is installed.

`cmake` can also be used:

```console
$ cmake --build cmake-build-release
```

# Running

You can run this interactively, as a background process, daemonize it ... no specific approach is prescribed.

```console
$ ./watch_syslog
```

There is, of course, a dependency on Kafka, and that is beyond the scope of this document. Just ensure that if topic auto-creation is not enabled, create the topic manually:

```console
$ ./kafka-topics.sh --bootstrap-server kafka.lavacro.net:9092 --create --topic syslog
```

# Pending enhancements

- Kafka schema ... currently there is no schema for this topic; the data is simply a serialized json string. While that makes the initial setup trivial, it invites errors such as malformed json.

- Avoid log scraping ... a future release as a ulogd2 plugin is planned

# Questions

**"Can't fluentd do the same?"**

Yes, but you would have to reconfigure syslog to send data to the `in_syslog` input plugin. Alternatively, you could use the `tail` plugin if fluentd is running on the same system where you want syslog parsing.

If you require a solution with a tiny footprint (e.g.: systems with limited resources line a Nanode VM from Linode), this might be a suitable solution. Plus, I couldn't pass up the opportunity to write something in C++.

**"Why not JNA in Java?"**

I don't think this is the right use case for JNA.

**"If the app stops and I restart it, will it resume where it left off"?**
At present, no. The app would need to maintain state to know the last entry
processed. Furthermore, if the *stop* is done (intentionally or via some
segmentation fault) and it is restarted after a log rotation, even with
state, it will have lost context of the last known entry.
