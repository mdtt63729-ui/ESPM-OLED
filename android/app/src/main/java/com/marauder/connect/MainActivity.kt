package com.marauder.connect

import android.app.PendingIntent
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.hardware.usb.UsbDevice
import android.hardware.usb.UsbManager
import android.os.Build
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.background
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
import androidx.compose.material3.MaterialTheme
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

class MainActivity : ComponentActivity() {

    companion object {
        private const val ACTION_USB_PERMISSION = "com.marauder.connect.USB_PERMISSION"
    }

    private lateinit var serial: UsbSerialManager

    private val log = mutableStateListOf<String>()
    private var status by mutableStateOf("Plug the board in with an OTG cable")
    private var connected by mutableStateOf(false)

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
            if (granted && device != null) {
                openDevice(device)
            } else {
                status = "USB permission denied"
            }
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        serial = UsbSerialManager(this)
        serial.onLine = { line -> runOnUiThread { appendLine(line) } }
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
                MarauderScreen(
                    connected = connected,
                    status = status,
                    log = log,
                    onConnect = { requestConnection() },
                    onDisconnect = {
                        serial.disconnect()
                        connected = false
                    },
                    onSend = { command -> sendCommand(command) },
                    onClear = { log.clear() }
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

    private fun appendLine(line: String) {
        log.add(line)
        if (log.size > 500) log.removeAt(0)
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
        val ok = serial.connect(device)
        connected = ok
        if (!ok) status = "Could not open the serial port"
    }

    private fun sendCommand(command: String) {
        val trimmed = command.trim()
        if (trimmed.isEmpty()) return
        appendLine("> $trimmed")
        if (!serial.send(trimmed)) {
            status = "Not connected"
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
fun MarauderScreen(
    connected: Boolean,
    status: String,
    log: List<String>,
    onConnect: () -> Unit,
    onDisconnect: () -> Unit,
    onSend: (String) -> Unit,
    onClear: () -> Unit
) {
    var input by remember { mutableStateOf("") }
    val listState = rememberLazyListState()

    LaunchedEffect(log.size) {
        if (log.isNotEmpty()) {
            listState.animateScrollToItem(log.size - 1)
        }
    }

    Scaffold(
        containerColor = MaterialTheme.colorScheme.background,
        topBar = {
            TopAppBar(
                title = {
                    Text(
                        "Marauder Connect",
                        fontWeight = FontWeight.SemiBold
                    )
                },
                colors = TopAppBarDefaults.topAppBarColors(
                    containerColor = MaterialTheme.colorScheme.surface,
                    titleContentColor = MaterialTheme.colorScheme.onSurface
                )
            )
        }
    ) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .padding(horizontal = 14.dp, vertical = 10.dp)
        ) {
            Card(
                colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.surface),
                shape = RoundedCornerShape(14.dp),
                modifier = Modifier.fillMaxWidth()
            ) {
                Column(Modifier.padding(14.dp)) {
                    Row {
                        Text(
                            text = if (connected) "OTG connected" else "OTG not connected",
                            color = if (connected) MarauderColors.primary else Color(0xFFFF8A80),
                            fontWeight = FontWeight.Medium,
                            fontSize = 15.sp
                        )
                    }
                    Spacer(Modifier.height(4.dp))
                    Text(
                        text = status,
                        color = Color(0xFF9AA5AA),
                        fontSize = 13.sp
                    )
                    Spacer(Modifier.height(10.dp))
                    Row {
                        Button(onClick = { if (connected) onDisconnect() else onConnect() }) {
                            Text(if (connected) "Disconnect" else "Connect")
                        }
                        Spacer(Modifier.width(10.dp))
                        OutlinedButton(onClick = onClear) {
                            Text("Clear log")
                        }
                    }
                }
            }

            Spacer(Modifier.height(10.dp))

            QuickCommands(onSend = onSend, enabled = connected)

            Spacer(Modifier.height(10.dp))

            Card(
                colors = CardDefaults.cardColors(containerColor = Color(0xFF0A0D0E)),
                shape = RoundedCornerShape(12.dp),
                modifier = Modifier
                    .fillMaxWidth()
                    .height(330.dp)
            ) {
                LazyColumn(
                    state = listState,
                    modifier = Modifier
                        .fillMaxSize()
                        .padding(10.dp)
                ) {
                    items(log) { line ->
                        Text(
                            text = line,
                            color = Color(0xFFB7E4C7),
                            fontFamily = FontFamily.Monospace,
                            fontSize = 12.sp
                        )
                    }
                }
            }

            Spacer(Modifier.height(10.dp))

            Row(modifier = Modifier.fillMaxWidth()) {
                OutlinedTextField(
                    value = input,
                    onValueChange = { input = it },
                    label = { Text("Command") },
                    singleLine = true,
                    modifier = Modifier.fillMaxWidth()
                )
            }

            Spacer(Modifier.height(8.dp))

            Button(
                onClick = {
                    onSend(input)
                    input = ""
                },
                enabled = connected && input.isNotBlank(),
                modifier = Modifier.fillMaxWidth()
            ) {
                Text("Send")
            }
        }
    }
}

@Composable
private fun QuickCommands(onSend: (String) -> Unit, enabled: Boolean) {
    val commands = listOf(
        "help" to "Help",
        "scanall" to "Scan AP",
        "list -a" to "List AP",
        "stopscan" to "Stop",
        "sniffprobe" to "Probe",
        "sniffbeacon" to "Beacon",
        "recon" to "Recon",
        "reboot" to "Reboot"
    )

    Column {
        commands.chunked(2).forEach { pair ->
            Row(modifier = Modifier.fillMaxWidth()) {
                pair.forEach { (command, label) ->
                    OutlinedButton(
                        onClick = { onSend(command) },
                        enabled = enabled,
                        modifier = Modifier
                            .weight(1f)
                            .padding(2.dp)
                    ) {
                        Text(label, fontSize = 12.sp)
                    }
                }
                if (pair.size == 1) {
                    Spacer(Modifier.weight(1f))
                }
            }
        }
    }
}
