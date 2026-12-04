package com.marauder.connect

import com.hoho.android.usbserial.driver.UsbSerialPort
import java.io.ByteArrayOutputStream
import kotlin.math.ceil

/**
 * Minimal esptool-protocol flasher for ESP32 over USB serial.
 *
 * Implements SLIP framing, SYNC, SPI_FLASH_BEGIN, SPI_FLASH_DATA and
 * SPI_FLASH_END, which is what esptool.py and esptool-js use. Flashing runs at
 * the current port baud rate; there is no baud change, so it is slower than a
 * desktop flasher but needs no extra protocol support.
 */
class EspFlasher(private val port: UsbSerialPort) {

    companion object {
        private const val SLIP_END = 0xC0
        private const val SLIP_ESC = 0xDB
        private const val SLIP_ESC_END = 0xDC
        private const val SLIP_ESC_ESC = 0xDD

        private const val OP_REQUEST = 0x00
        private const val OP_RESPONSE = 0x01

        private const val CMD_FLASH_BEGIN = 0x02
        private const val CMD_FLASH_DATA = 0x03
        private const val CMD_FLASH_END = 0x04
        private const val CMD_SYNC = 0x08

        private const val BLOCK_SIZE = 0x4000
        private const val CHECKSUM_SEED = 0xEF
    }

    var onLog: ((String) -> Unit)? = null
    var onProgress: ((Int, Long, Long) -> Unit)? = null

    @Volatile
    var cancelled = false

    private val readBuffer = ByteArrayOutputStream()

    /** Hard reset into the serial bootloader using DTR/RTS, like esptool. */
    fun enterBootloader() {
        onLog?.invoke("Resetting into bootloader")
        port.dtr = false
        port.rts = true
        Thread.sleep(120)
        port.dtr = true
        port.rts = false
        Thread.sleep(60)
        port.dtr = false
        Thread.sleep(60)
    }

    fun flash(image: ByteArray, offset: Int): Boolean {
        cancelled = false
        onLog?.invoke("Image size ${image.size} bytes at 0x${offset.toString(16)}")

        if (!sync()) {
            onLog?.invoke("SYNC failed - is the board in bootloader mode?")
            return false
        }

        val blocks = ceil(image.size.toDouble() / BLOCK_SIZE).toInt()
        val beginData = ByteArray(16)
        putInt(beginData, 0, image.size)
        putInt(beginData, 4, blocks)
        putInt(beginData, 8, BLOCK_SIZE)
        putInt(beginData, 12, offset)
        if (!command(CMD_FLASH_BEGIN, beginData, 0, 30000)) {
            onLog?.invoke("FLASH_BEGIN failed")
            return false
        }
        onLog?.invoke("Erase done, writing $blocks blocks")

        var written = 0L
        for (seq in 0 until blocks) {
            if (cancelled) {
                onLog?.invoke("Cancelled by user")
                return false
            }
            val start = seq * BLOCK_SIZE
            val length = minOf(BLOCK_SIZE, image.size - start)
            val payload = ByteArray(16 + length)
            putInt(payload, 0, length)
            putInt(payload, 4, seq)
            putInt(payload, 8, 0)
            putInt(payload, 12, 0)
            System.arraycopy(image, start, payload, 16, length)

            if (!command(CMD_FLASH_DATA, payload, checksum(payload, 16, length), 20000)) {
                onLog?.invoke("FLASH_DATA failed at block $seq")
                return false
            }
            written += length
            val percent = ((written * 100) / image.size).toInt()
            onProgress?.invoke(percent, written, image.size.toLong())
        }

        val endData = ByteArray(4)
        putInt(endData, 0, 0)
        if (!command(CMD_FLASH_END, endData, 0, 30000)) {
            onLog?.invoke("FLASH_END failed")
            return false
        }
        onLog?.invoke("Flash complete: $written bytes written")
        return true
    }

    private fun sync(): Boolean {
        repeat(7) { attempt ->
            val data = ByteArray(36)
            data[0] = 0x07
            data[1] = 0x07
            data[2] = 0x12
            data[3] = 0x20
            for (i in 4 until 36) data[i] = 0x55.toByte()
            if (command(CMD_SYNC, data, 0, 1500)) {
                onLog?.invoke("SYNC ok on attempt ${attempt + 1}")
                return true
            }
            Thread.sleep(80)
        }
        return false
    }

    private fun command(op: Int, data: ByteArray, checksum: Int, timeoutMs: Int): Boolean {
        val packet = ByteArrayOutputStream()
        packet.write(OP_REQUEST)
        packet.write(op)
        packet.write(data.size and 0xFF)
        packet.write((data.size shr 8) and 0xFF)
        packet.write(checksum and 0xFF)
        packet.write((checksum shr 8) and 0xFF)
        packet.write((checksum shr 16) and 0xFF)
        packet.write((checksum shr 24) and 0xFF)
        packet.write(data)
        sendSlip(packet.toByteArray())
        return readResponse(op, timeoutMs)
    }

    private fun sendSlip(payload: ByteArray) {
        val out = ByteArrayOutputStream()
        out.write(SLIP_END)
        for (b in payload) {
            val v = b.toInt() and 0xFF
            when (v) {
                SLIP_END -> {
                    out.write(SLIP_ESC); out.write(SLIP_ESC_END)
                }
                SLIP_ESC -> {
                    out.write(SLIP_ESC); out.write(SLIP_ESC_ESC)
                }
                else -> out.write(v)
            }
        }
        out.write(SLIP_END)
        port.write(out.toByteArray(), 5000)
    }

    private fun readResponse(expectedOp: Int, timeoutMs: Int): Boolean {
        val deadline = System.currentTimeMillis() + timeoutMs
        val chunk = ByteArray(1024)
        readBuffer.reset()

        while (System.currentTimeMillis() < deadline) {
            val count = try {
                port.read(chunk, 100)
            } catch (e: Exception) {
                onLog?.invoke("Read error: ${e.message}")
                return false
            }
            if (count > 0) readBuffer.write(chunk, 0, count)
            val frame = extractFrame()
            if (frame != null) {
                return parseResponse(frame, expectedOp)
            }
        }
        return false
    }

    private fun extractFrame(): ByteArray? {
        val raw = readBuffer.toByteArray()
        var start = -1
        var end = -1
        for (i in raw.indices) {
            if ((raw[i].toInt() and 0xFF) == SLIP_END) {
                if (start < 0) start = i else { end = i; break }
            }
        }
        if (start < 0 || end < 0) return null

        val body = raw.copyOfRange(start + 1, end)
        readBuffer.reset()
        if (end + 1 < raw.size) readBuffer.write(raw, end + 1, raw.size - end - 1)

        val out = ByteArrayOutputStream()
        var i = 0
        while (i < body.size) {
            val v = body[i].toInt() and 0xFF
            if (v == SLIP_ESC && i + 1 < body.size) {
                val n = body[i + 1].toInt() and 0xFF
                out.write(if (n == SLIP_ESC_END) SLIP_END else if (n == SLIP_ESC_ESC) SLIP_ESC else n)
                i += 2
            } else {
                out.write(v)
                i += 1
            }
        }
        return out.toByteArray()
    }

    private fun parseResponse(frame: ByteArray, expectedOp: Int): Boolean {
        if (frame.size < 8) return false
        if ((frame[0].toInt() and 0xFF) != OP_RESPONSE) return false
        val op = frame[1].toInt() and 0xFF
        val value = (frame[4].toInt() and 0xFF) or
            ((frame[5].toInt() and 0xFF) shl 8) or
            ((frame[6].toInt() and 0xFF) shl 16) or
            ((frame[7].toInt() and 0xFF) shl 24)
        if (op != expectedOp) return false
        return value == 0
    }

    private fun checksum(data: ByteArray, offset: Int, length: Int): Int {
        var state = CHECKSUM_SEED
        for (i in offset until offset + length) {
            state = state xor (data[i].toInt() and 0xFF)
        }
        return state
    }

    private fun putInt(target: ByteArray, offset: Int, value: Int) {
        target[offset] = (value and 0xFF).toByte()
        target[offset + 1] = ((value shr 8) and 0xFF).toByte()
        target[offset + 2] = ((value shr 16) and 0xFF).toByte()
        target[offset + 3] = ((value shr 24) and 0xFF).toByte()
    }
}
