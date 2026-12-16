/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#pragma once

#include <cstdint>
#include <cstddef>
#include <mutex>
#include <string>
#include <vector>

namespace smulti {

enum class LogLevel : int {
	Info    = 0,
	Success = 1,
	Warning = 2,
	Error   = 3,
};

struct LogEntry {
	uint64_t    seq      {0};
	int64_t     epoch_ms {0};
	LogLevel    level    {LogLevel::Info};
	std::string source;
	std::string message;
};

/**
 * EventLog — thread-safe, bounded activity log for the dock's Logs tab.
 *
 * Pure C++ (no libobs/Qt) so it can be unit-tested with the core suite.
 * Entries are kept in a ring limited to kMaxEntries; the oldest entry is
 * evicted when the buffer is full. `seq` is monotonically increasing and
 * never reset by clear(), so a reader can poll since(last_seq) cheaply and
 * detect a clear() through generation().
 */
class EventLog {
public:
	static constexpr size_t kMaxEntries = 500;

	/** Append one entry; returns its sequence number. */
	uint64_t push(LogLevel level, const std::string &source, const std::string &message);

	/** Copy of every retained entry with seq > after_seq, oldest first. */
	std::vector<LogEntry> since(uint64_t after_seq) const;

	/** Drop all entries (sequence numbers keep advancing). */
	void clear();

	/** Incremented on every clear() so readers can reset their view. */
	uint64_t generation() const;

	size_t size() const;

private:
	mutable std::mutex    m_mutex;
	std::vector<LogEntry> m_entries;
	uint64_t              m_next_seq   {1};
	uint64_t              m_generation {0};
};

} // namespace smulti
