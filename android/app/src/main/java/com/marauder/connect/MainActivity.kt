package com.marauder.connect

import android.app.PendingIntent
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.hardware.usb.UsbDevice
import android.hardware.usb.UsbManager
import android.net.Uri
import android.os.Build
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.rememberLazyListState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.material3.TopAppBar
import androidx.compose.material3.TopAppBarDefaults
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateListOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.lifecycle.lifecycleScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch

class MainActivity : ComponentActivity() {

    companion object {
        private const val ACTION_USB_PERMISSION = "com.marauder.connect.USB_PERMISSION"
    }

    private lateinit var serial: UsbSerialManager

    private val console = mutableStateListOf<String>()
    private val events = mutableStateListOf<LogEntry>()
    private val flashLog = mutableStateListOf<String>()

    private var status by mutableStateOf("Plug the board in with an OTG cable")
    private var connected by mutableStateOf(false)
    private var flashing by mutableStateOf(false)
    private var flashProgress by mutableStateOf(0f)
    private var imageName by mutableStateOf<String?>(null)
    private var imageBytes: ByteArray? = null

    private val permissionReceiver = object : BroadcastReceiver() {
        override fun onReceive(context: Context, intent: Intent) {
            if (intent.action != ACTION_USB_PERMISSION) return
            val device: UsbDevice? = if (Build.VERSION.SDK_INT >= 33) {
                intent.getParcelableExtra(UsbManager.EXTRA_DEVICE, UsbDevice::class.java)
            } else {
                @Suppress("DEPRECATION")
                intent.getParcelableExtra(UsbManager.EXTRA_DEVICE)
            }
            val granted = intent.getBooleanExtra(UsbManager.EXTRA_PERMISSION_GRANTED, false)
            if (granted && device != null) openDevice(device) else status = "USB permission denied"
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        serial = UsbSerialManager(this)
        serial.onLine = { line ->
            runOnUiThread {
                console.add(line)
                if (console.size > 800) console.removeAt(0)
                val entry = MarauderParser.parse(line)
                events.add(entry)
                if (events.size > 800) events.removeAt(0)
            }
        }
        serial.onStatus = { message -> runOnUiThread { status = message } }

        val filter = IntentFilter(ACTION_USB_PERMISSION)
        if (Build.VERSION.SDK_INT >= 33) {
            registerReceiver(permissionReceiver, filter, Context.RECEIVER_NOT_EXPORTED)
        } else {
            @Suppress("UnspecifiedRegisterReceiverFlag")
            registerReceiver(permissionReceiver, filter)
        }

        setContent {
            MarauderTheme {
                MarauderApp(
                    connected = connected,
                    status = status,
                    console = console,
                    events = events,
                    flashLog = flashLog,
                    flashing = flashing,
                    flashProgress = flashProgress,
                    imageName = imageName,
                    onConnect = { requestConnection() },
                    onDisconnect = {
                        serial.disconnect()
                        connected = false
                    },
                    onSend = { sendCommand(it) },
                    onClearConsole = { console.clear() },
                    onClearEvents = { events.clear() },
                    onPickFile = { uri -> loadImage(uri) },
                    onFlash = { offset -> startFlash(offset) }
                )
            }
        }
    }

    override fun onDestroy() {
        super.onDestroy()
        try {
            unregisterReceiver(permissionReceiver)
        } catch (_: Exception) {
        }
        serial.disconnect()
    }

    private fun requestConnection() {
        val devices = serial.devices()
        if (devices.isEmpty()) {
            status = "No USB device found. Check the OTG cable."
            return
        }
        val device = devices.first()
        if (serial.hasPermission(device)) {
            openDevice(device)
            return
        }
        val pendingFlags = if (Build.VERSION.SDK_INT >= 31) {
            PendingIntent.FLAG_MUTABLE or PendingIntent.FLAG_UPDATE_CURRENT
        } else {
            PendingIntent.FLAG_UPDATE_CURRENT
        }
        val intent = Intent(ACTION_USB_PERMISSION).setPackage(packageName)
        val pending = PendingIntent.getBroadcast(this, 0, intent, pendingFlags)
        status = "Waiting for USB permission"
        serial.usbManagerInstance().requestPermission(device, pending)
    }

    private fun openDevice(device: UsbDevice) {
        status = "Opening ${device.productName ?: "device"}"
        connected = serial.connect(device)
        if (!connected) status = "Could not open the serial port"
    }

    private fun sendCommand(command: String) {
        val trimmed = command.trim()
        if (trimmed.isEmpty()) return
        console.add("> $trimmed")
        if (!serial.send(trimmed)) status = "Not connected"
    }

    private fun loadImage(uri: Uri) {
        try {
            val bytes = contentResolver.openInputStream(uri)?.use { it.readBytes() }
            if (bytes == null || bytes.isEmpty()) {
                status = "Could not read the file"
                return
            }
            imageBytes = bytes
            imageName = uri.lastPathSegment?.substringAfterLast('/') ?: "firmware.bin"
            status = "Loaded ${bytes.size} bytes"
            flashLog.add("Loaded ${bytes.size} bytes from $imageName")
        } catch (e: Exception) {
            status = "Read error: ${e.message}"
        }
    }

    private fun startFlash(offset: Int) {
        val bytes = imageBytes
        if (bytes == null) {
            status = "Pick a .bin file first"
            return
        }
        val port = serial.rawPort()
        if (port == null) {
            status = "Connect the board first"
            return
        }
        flashing = true
        flashProgress = 0f
        flashLog.clear()
        flashLog.add("Starting flash at 0x${offset.toString(16)}")
        serial.pauseReading()

        lifecycleScope.launch(Dispatchers.IO) {
            var success = false
            try {
                val flasher = EspFlasher(port)
                flasher.onLog = { line ->
                    runOnUiThread {
                        flashLog.add(line)
                        if (flashLog.size > 500) flashLog.removeAt(0)
                    }
                }
                flasher.onProgress = { percent, _, _ ->
                    runOnUiThread { flashProgress = percent / 100f }
                }
                flasher.enterBootloader()
                Thread.sleep(250)
                success = flasher.flash(bytes, offset)
            } catch (e: Exception) {
                runOnUiThread { flashLog.add("Exception: ${e.message}") }
            }
            val ok = success
            runOnUiThread {
                flashing = false
                status = if (ok) "Flash complete" else "Flash failed"
                serial.resumeReading()
            }
        }
    }
}

private val MarauderColors = darkColorScheme(
    primary = Color(0xFF7FD1AE),
    onPrimary = Color(0xFF00382A),
    secondary = Color(0xFF8FD3FF),
    background = Color(0xFF0E1113),
    surface = Color(0xFF161B1E),
    onSurface = Color(0xFFE2E6E8)
)

@Composable
fun MarauderTheme(content: @Composable () -> Unit) {
    MaterialTheme(colorScheme = MarauderColors, content = content)
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun MarauderApp(
    connected: Boolean,
    status: String,
    console: List<String>,
    events: List<LogEntry>,
    flashLog: List<String>,
    flashing: Boolean,
    flashProgress: Float,
    imageName: String?,
    onConnect: () -> Unit,
    onDisconnect: () -> Unit,
    onSend: (String) -> Unit,
    onClearConsole: () -> Unit,
    onClearEvents: () -> Unit,
    onPickFile: (Uri) -> Unit,
    onFlash: (Int) -> Unit
) {
    var tab by remember { mutableStateOf(0) }
    val titles = listOf("Console", "Flash", "Results", "Device")

    Scaffold(
        containerColor = MaterialTheme.colorScheme.background,
        topBar = {
            TopAppBar(
                title = { Text("Marauder Connect", fontWeight = FontWeight.SemiBold) },
                colors = TopAppBarDefaults.topAppBarColors(
                    containerColor = MaterialTheme.colorScheme.surface,
                    titleContentColor = MaterialTheme.colorScheme.onSurface
                )
            )
        },
        bottomBar = {
            NavigationBar(containerColor = MaterialTheme.colorScheme.surface) {
                titles.forEachIndexed { index, title ->
                    NavigationBarItem(
                        selected = tab == index,
                        onClick = { tab = index },
                        icon = { Text(title.take(1)) },
                        label = { Text(title, fontSize = 11.sp) }
                    )
                }
            }
        }
    ) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(horizontal = 12.dp, vertical = 8.dp)
        ) {
            StatusCard(connected, status, onConnect, onDisconnect)
            Spacer(Modifier.height(8.dp))
            when (tab) {
                0 -> ConsoleTab(console, connected, onSend, onClearConsole)
                1 -> FlashTab(imageName, flashing, flashProgress, flashLog, onPickFile, onFlash)
                2 -> ResultsTab(events, onClearEvents)
                else -> DeviceTab(connected, status, console.size, events.size)
            }
        }
    }
}

@Composable
private fun StatusCard(connected: Boolean, status: String, onConnect: () -> Unit, onDisconnect: () -> Unit) {
    Card(
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface),
        shape = RoundedCornerShape(14.dp),
        modifier = Modifier.fillMaxWidth()
    ) {
        Column(Modifier.padding(12.dp)) {
            Row(verticalAlignment = androidx.compose.ui.Alignment.CenterVertically) {
                Text(
                    text = if (connected) "OTG connected" else "OTG not connected",
                    color = if (connected) MarauderColors.primary else Color(0xFFFF8A80),
                    fontWeight = FontWeight.Medium,
                    fontSize = 14.sp
                )
                Spacer(Modifier.width(10.dp))
                Text(status, color = Color(0xFF9AA5AA), fontSize = 12.sp)
            }
            Spacer(Modifier.height(8.dp))
            Row {
                Button(onClick = { if (connected) onDisconnect() else onConnect() }) {
                    Text(if (connected) "Disconnect" else "Connect")
                }
            }
        }
    }
}

@Composable
private fun ConsoleTab(console: List<String>, connected: Boolean, onSend: (String) -> Unit, onClear: () -> Unit) {
    var input by remember { mutableStateOf("") }
    val state = rememberLazyListState()

    LaunchedEffect(console.size) {
        if (console.isNotEmpty()) state.animateScrollToItem(console.size - 1)
    }

    Column(Modifier.fillMaxSize()) {
        QuickCommands(connected, onSend)
        Spacer(Modifier.height(6.dp))
        Card(
            colors = CardDefaults.cardColors(containerColor = Color(0xFF0A0D0E)),
            shape = RoundedCornerShape(12.dp),
            modifier = Modifier.fillMaxWidth().height(300.dp)
        ) {
            LazyColumn(state = state, modifier = Modifier.fillMaxSize().padding(8.dp)) {
                items(console) { line ->
                    Text(line, color = Color(0xFFB7E4C7), fontFamily = FontFamily.Monospace, fontSize = 11.sp)
                }
            }
        }
        Spacer(Modifier.height(6.dp))
        Row {
            OutlinedTextField(
                value = input,
                onValueChange = { input = it },
                label = { Text("Command") },
                singleLine = true,
                modifier = Modifier.fillMaxWidth()
            )
        }
        Spacer(Modifier.height(6.dp))
        Row {
            Button(
                onClick = { onSend(input); input = "" },
                enabled = connected && input.isNotBlank(),
                modifier = Modifier.fillMaxWidth()
            ) { Text("Send") }
            Spacer(Modifier.width(6.dp))
            OutlinedButton(onClick = onClear) { Text("Clear") }
        }
    }
}

@Composable
private fun QuickCommands(connected: Boolean, onSend: (String) -> Unit) {
    val commands = listOf(
        "help" to "Help", "scanall" to "Scan AP", "list -a" to "List AP", "stopscan" to "Stop",
        "sniffprobe" to "Probe", "sniffbeacon" to "Beacon", "blespam" to "BLE spam", "recon" to "Recon"
    )
    Column {
        commands.chunked(4).forEach { row ->
            Row(Modifier.fillMaxWidth()) {
                row.forEach { (command, label) ->
                    OutlinedButton(
                        onClick = { onSend(command) },
                        enabled = connected,
                        modifier = Modifier.weight(1f).padding(1.dp)
                    ) { Text(label, fontSize = 10.sp) }
                }
            }
        }
    }
}

@Composable
private fun FlashTab(
    imageName: String?,
    flashing: Boolean,
    progress: Float,
    flashLog: List<String>,
    onPickFile: (Uri) -> Unit,
    onFlash: (Int) -> Unit
) {
    val picker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) onPickFile(uri)
    }
    var offsetText by remember { mutableStateOf("0x0") }
    val state = rememberLazyListState()

    LaunchedEffect(flashLog.size) {
        if (flashLog.isNotEmpty()) state.animateScrollToItem(flashLog.size - 1)
    }

    Column(Modifier.fillMaxSize()) {
        Card(
            colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface),
            shape = RoundedCornerShape(14.dp),
            modifier = Modifier.fillMaxWidth()
        ) {
            Column(Modifier.padding(12.dp)) {
                Text(
                    text = imageName ?: "No firmware selected",
                    color = MaterialTheme.colorScheme.onSurface,
                    fontSize = 13.sp
                )
                Spacer(Modifier.height(8.dp))
                Row {
                    OutlinedButton(onClick = { picker.launch(arrayOf("*/*")) }) { Text("Choose .bin") }
                    Spacer(Modifier.width(8.dp))
                    OutlinedTextField(
                        value = offsetText,
                        onValueChange = { offsetText = it },
                        label = { Text("Offset") },
                        singleLine = true,
                        modifier = Modifier.width(120.dp)
                    )
                }
                Spacer(Modifier.height(8.dp))
                Button(
                    onClick = {
                        val offset = offsetText.trim().removePrefix("0x").removePrefix("0X").toIntOrNull(16) ?: 0
                        onFlash(offset)
                    },
                    enabled = !flashing && imageName != null,
                    modifier = Modifier.fillMaxWidth()
                ) { Text(if (flashing) "Flashing..." else "Flash firmware") }
                if (flashing) {
                    Spacer(Modifier.height(8.dp))
                    LinearProgressIndicator(progress = progress, modifier = Modifier.fillMaxWidth())
                    Spacer(Modifier.height(4.dp))
                    Text("${(progress * 100).toInt()}%", fontSize = 12.sp, color = MarauderColors.primary)
                }
            }
        }
        Spacer(Modifier.height(8.dp))
        Card(
            colors = CardDefaults.cardColors(containerColor = Color(0xFF0A0D0E)),
            shape = RoundedCornerShape(12.dp),
            modifier = Modifier.fillMaxWidth().height(300.dp)
        ) {
            LazyColumn(state = state, modifier = Modifier.fillMaxSize().padding(8.dp)) {
                items(flashLog) { line ->
                    Text(line, color = Color(0xFFFFD8A8), fontFamily = FontFamily.Monospace, fontSize = 11.sp)
                }
            }
        }
    }
}

@Composable
private fun ResultsTab(events: List<LogEntry>, onClear: () -> Unit) {
    val state = rememberLazyListState()
    LaunchedEffect(events.size) {
        if (events.isNotEmpty()) state.animateScrollToItem(events.size - 1)
    }

    Column(Modifier.fillMaxSize()) {
        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) {
            Text(
                "Networks ${events.count { it.kind == EntryKind.NETWORK }}  " +
                    "Devices ${events.count { it.kind == EntryKind.DEVICE }}  " +
                    "Attacks ${events.count { it.kind == EntryKind.ATTACK }}",
                fontSize = 12.sp,
                color = Color(0xFF9AA5AA)
            )
            OutlinedButton(onClick = onClear) { Text("Clear", fontSize = 11.sp) }
        }
        Spacer(Modifier.height(6.dp))
        Card(
            colors = CardDefaults.cardColors(containerColor = Color(0xFF0A0D0E)),
            shape = RoundedCornerShape(12.dp),
            modifier = Modifier.fillMaxWidth().height(440.dp)
        ) {
            LazyColumn(state = state, modifier = Modifier.fillMaxSize().padding(8.dp)) {
                items(events) { entry ->
                    Row {
                        Text(
                            text = when (entry.kind) {
                                EntryKind.NETWORK -> "NET "
                                EntryKind.DEVICE -> "DEV "
                                EntryKind.ATTACK -> "ATK "
                                EntryKind.ERROR -> "ERR "
                                EntryKind.CONSOLE -> "LOG "
                            },
                            color = when (entry.kind) {
                                EntryKind.NETWORK -> Color(0xFF8FD3FF)
                                EntryKind.DEVICE -> Color(0xFFC6A6FF)
                                EntryKind.ATTACK -> Color(0xFFFF8A80)
                                EntryKind.ERROR -> Color(0xFFFFB86B)
                                EntryKind.CONSOLE -> Color(0xFF6E7A80)
                            },
                            fontFamily = FontFamily.Monospace,
                            fontSize = 11.sp
                        )
                        Text(
                            text = entry.text,
                            color = Color(0xFFB7E4C7),
                            fontFamily = FontFamily.Monospace,
                            fontSize = 11.sp
                        )
                    }
                }
            }
        }
    }
}

@Composable
private fun DeviceTab(connected: Boolean, status: String, consoleCount: Int, eventCount: Int) {
    Card(
        colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface),
        shape = RoundedCornerShape(14.dp),
        modifier = Modifier.fillMaxWidth()
    ) {
        Column(Modifier.padding(14.dp)) {
            Text("Connection", fontWeight = FontWeight.SemiBold, color = MarauderColors.primary)
            Spacer(Modifier.height(6.dp))
            Text("State: ${if (connected) "connected" else "disconnected"}", fontSize = 13.sp, color = Color(0xFFE2E6E8))
            Text("Baud: 115200 8N1", fontSize = 13.sp, color = Color(0xFFE2E6E8))
            Text("Status: $status", fontSize = 13.sp, color = Color(0xFF9AA5AA))
            Spacer(Modifier.height(10.dp))
            Text("Session", fontWeight = FontWeight.SemiBold, color = MarauderColors.primary)
            Spacer(Modifier.height(6.dp))
            Text("Console lines: $consoleCount", fontSize = 13.sp, color = Color(0xFFE2E6E8))
            Text("Parsed events: $eventCount", fontSize = 13.sp, color = Color(0xFFE2E6E8))
            Spacer(Modifier.height(10.dp))
            Text(
                "Firmware info: type protocolinfo in the Console tab.",
                fontSize = 12.sp,
                color = Color(0xFF9AA5AA)
            )
        }
    }
}
