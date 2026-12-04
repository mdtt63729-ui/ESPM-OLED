package com.marauder.connect

import android.content.Context
import android.hardware.usb.UsbDevice
import android.hardware.usb.UsbDeviceConnection
import android.hardware.usb.UsbManager
import com.hoho.android.usbserial.driver.UsbSerialDriver
import com.hoho.android.usbserial.driver.UsbSerialPort
import com.hoho.android.usbserial.driver.UsbSerialProber

/**
 * Thin wrapper over usb-serial-for-android.
 *
 * One port, one reader thread. Every completed line is handed to onLine, so the
 * UI never parses the byte stream itself.
 */
class UsbSerialManager(private val context: Context) {

    companion object {
        const val BAUD = 115200
    }

    private val usbManager =
        context.getSystemService(Context.USB_SERVICE) as UsbManager

    private var port: UsbSerialPort? = null
    private var connection: UsbDeviceConnection? = null
    private var reader: Thread? = null

    @Volatile
    private var reading = false

    var onLine: ((String) -> Unit)? = null
    var onStatus: ((String) -> Unit)? = null

    fun devices(): List<UsbDevice> = usbManager.deviceList.values.toList()

    fun drivers(): List<UsbSerialDriver> =
        UsbSerialProber.getDefaultProber().findAllDrivers(usbManager)

    fun hasPermission(device: UsbDevice): Boolean = usbManager.hasPermission(device)

    fun usbManagerInstance(): UsbManager = usbManager

    fun connect(device: UsbDevice): Boolean {
        val driver = drivers().firstOrNull { it.device.deviceId == device.deviceId }
            ?: drivers().firstOrNull()
            ?: run {
                onStatus?.invoke("No serial driver for this device")
                return false
            }

        if (!usbManager.hasPermission(driver.device)) {
            onStatus?.invoke("USB permission not granted")
            return false
        }

        val conn = usbManager.openDevice(driver.device)
        if (conn == null) {
            onStatus?.invoke("Could not open USB device")
            return false
        }

        val serialPort = driver.ports.firstOrNull()
        if (serialPort == null) {
            onStatus?.invoke("Device has no serial port")
            conn.close()
            return false
        }

        return try {
            serialPort.open(conn)
            serialPort.setParameters(
                BAUD,
                8,
                UsbSerialPort.STOPBITS_1,
                UsbSerialPort.PARITY_NONE
            )
            serialPort.dtr = true
            serialPort.rts = true
            port = serialPort
            connection = conn
            startReader()
            onStatus?.invoke("Connected at $BAUD baud")
            true
        } catch (e: Exception) {
            onStatus?.invoke("Open failed: ${e.message}")
            try {
                conn.close()
            } catch (_: Exception) {
            }
            false
        }
    }

    private fun startReader() {
        reading = true
        reader = Thread {
            val buffer = ByteArray(4096)
            val line = StringBuilder()
            while (reading) {
                val p = port ?: break
                try {
                    val count = p.read(buffer, 1000)
                    for (i in 0 until count) {
                        val c = buffer[i].toInt().toChar()
                        if (c == '\n') {
                            val text = line.toString().trimEnd('\r')
                            line.setLength(0)
                            if (text.isNotEmpty()) onLine?.invoke(text)
                        } else if (line.length < 1024) {
                            line.append(c)
                        }
                    }
                } catch (e: Exception) {
                    if (reading) onStatus?.invoke("Read error: ${e.message}")
                    break
                }
            }
        }.also {
            it.isDaemon = true
            it.start()
        }
    }

    fun send(command: String): Boolean {
        val p = port ?: return false
        return try {
            p.write((command + "\r\n").toByteArray(), 2000)
            true
        } catch (e: Exception) {
            onStatus?.invoke("Write error: ${e.message}")
            false
        }
    }

    fun disconnect() {
        reading = false
        reader?.interrupt()
        reader = null
        try {
            port?.close()
        } catch (_: Exception) {
        }
        try {
            connection?.close()
        } catch (_: Exception) {
        }
        port = null
        connection = null
        onStatus?.invoke("Disconnected")
    }

    fun isConnected(): Boolean = port != null

    /** Stop the reader so the flasher can own the port exclusively. */
    fun pauseReading() {
        reading = false
        reader?.interrupt()
        reader = null
    }

    /** Start the reader again after flashing. */
    fun resumeReading() {
        if (port != null && reader == null) startReader()
    }

    fun rawPort(): UsbSerialPort? = port
}
