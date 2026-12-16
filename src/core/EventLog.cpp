/*
StreamMulticast — OBS Multi-RTMP Plugin with Per-Output Re-Encode
Copyright (C) 2026 Avanatro <contact@avanatro.com>

GPLv2 — see LICENSE for full text.
*/

#include "EventLog.hpp"

#include <chrono>

namespace smulti {

uint64_t EventLog::push(LogLevel level, const std::string &source, const std::string &message)
{
	std::lock_guard<std::mutex> lock(m_mutex);

	LogEntry entry;
	entry.seq = m_next_seq++;
	entry.epoch_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::system_clock::now().time_since_epoch()).count();
	entry.level = level;
	entry.source = source;
	entry.message = message;

	if (m_entries.size() >= kMaxEntries)
		m_entries.erase(m_entries.begin());
	m_entries.push_back(std::move(entry));
	return m_entries.back().seq;
}

std::vector<LogEntry> EventLog::since(uint64_t after_seq) const
{
	std::lock_guard<std::mutex> lock(m_mutex);

	std::vector<LogEntry> out;
	for (const auto &entry : m_entries) {
		if (entry.seq > after_seq)
			out.push_back(entry);
	}
	return out;
}

void EventLog::clear()
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_entries.clear();
	++m_generation;
}

uint64_t EventLog::generation() const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return m_generation;
}

size_t EventLog::size() const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return m_entries.size();
}

} // namespace smulti
