package com.marauder.connect

/**
 * Turns raw CLI lines into structured entries.
 *
 * Nothing is invented: the raw line is always kept, and fields are only filled
 * in when the device actually printed them.
 */
enum class EntryKind { CONSOLE, NETWORK, DEVICE, ATTACK, ERROR }

data class LogEntry(
    val kind: EntryKind,
    val text: String,
    val mac: String?,
    val rssi: Int?,
    val channel: Int?,
    val timeMs: Long
) {
    // Aliases used by the redesigned UI.
    val category: String get() = kind.name
    val message: String get() = text
}

object MarauderParser {

    private val macRegex = Regex("([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}")
    private val rssiRegex = Regex("(?i)rssi[:\\s]*(-?\\d{1,3})")
    private val channelRegex = Regex("(?i)(?:ch(?:annel)?[:\\s]*)(\\d{1,3})")
    private val attackWords = listOf("deauth", "spam", "attack", "rickroll", "beacon spam", "karma", "evil portal")
    private val errorWords = listOf("error", "failed", "not supported", "unable", "invalid")

    fun parse(line: String): LogEntry {
        val text = line.trim()
        val mac = macRegex.find(text)?.value
        val rssi = rssiRegex.find(text)?.groupValues?.getOrNull(1)?.toIntOrNull()
        val channel = channelRegex.find(text)?.groupValues?.getOrNull(1)?.toIntOrNull()
        val lower = text.lowercase()

        val kind = when {
            errorWords.any { lower.contains(it) } -> EntryKind.ERROR
            attackWords.any { lower.contains(it) } -> EntryKind.ATTACK
            mac != null && channel != null -> EntryKind.NETWORK
            mac != null -> EntryKind.DEVICE
            else -> EntryKind.CONSOLE
        }

        return LogEntry(kind, text, mac, rssi, channel, System.currentTimeMillis())
    }
}
