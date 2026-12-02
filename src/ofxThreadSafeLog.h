#ifndef __CollectionTable__ofxThreadSafeLog__
#define __CollectionTable__ofxThreadSafeLog__

#include "ofMain.h"
#include <atomic>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

class ofxThreadSafeLog: public ofThread {
public:
	static ofxThreadSafeLog* one();

	// Each file is truncated on its first use in a session. Accepted rvalues are moved.
	void append(const std::string &logFile, const std::string &line);
	void append(const std::string &logFile, std::string &&line);
	void append(std::string &&logFile, const std::string &line);
	void append(std::string &&logFile, std::string &&line);
	// The background writer calls makeLines. Capture an owned snapshot in it.
	void appendBatch(std::string logFile, std::function<std::vector<std::string>()> makeLines);
	void close(); // Call after logging is finished; drains accepted messages.
	void setPrintToConsole(bool print);

private:
	struct Entry {
		std::string file;
		std::string line;
		std::function<std::vector<std::string>()> makeLines;
		bool mirrorBatch = false;
	};
	struct Slot {
		std::atomic<std::size_t> sequence;
		Entry entry;
	};
	static const std::size_t capacity = 20000;
	static const std::size_t closedBit = std::size_t(1) << (sizeof(std::size_t) * 8 - 1);

	ofxThreadSafeLog();
	template <typename File, typename Line>
	void appendImpl(File &&logFile, Line &&line);
	template <typename MakeEntry>
	void enqueue(MakeEntry makeEntry);
	bool tryEnqueue(Entry &entry);
	bool tryDequeue(Entry &entry);
	void threadedFunction();

	std::unique_ptr<Slot[]> slots;
	std::atomic<std::size_t> enqueuePos{0};
	std::atomic<std::size_t> dequeuePos{0};
	// High bit closes admission; remaining bits count producers already admitted.
	std::atomic<std::size_t> producers{0};
	std::atomic<bool> alsoPrintToConsole{false};
};
#endif
