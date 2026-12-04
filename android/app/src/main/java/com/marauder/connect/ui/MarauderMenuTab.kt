package com.marauder.connect.ui

import androidx.compose.animation.AnimatedContent
import androidx.compose.animation.core.FastOutSlowInEasing
import androidx.compose.animation.core.RepeatMode
import androidx.compose.animation.core.animateFloat
import androidx.compose.animation.core.infiniteRepeatable
import androidx.compose.animation.core.rememberInfiniteTransition
import androidx.compose.animation.core.tween
import androidx.compose.foundation.Canvas
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.grid.GridCells
import androidx.compose.foundation.lazy.grid.LazyVerticalGrid
import androidx.compose.foundation.lazy.grid.items
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.shape.CircleShape
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.automirrored.rounded.ArrowBack
import androidx.compose.material.icons.rounded.Bluetooth
import androidx.compose.material.icons.rounded.Bolt
import androidx.compose.material.icons.rounded.DeveloperBoard
import androidx.compose.material.icons.rounded.ListAlt
import androidx.compose.material.icons.rounded.PlayArrow
import androidx.compose.material.icons.rounded.Radar
import androidx.compose.material.icons.rounded.RestartAlt
import androidx.compose.material.icons.rounded.Sensors
import androidx.compose.material.icons.rounded.StopCircle
import androidx.compose.material.icons.rounded.Wifi
import androidx.compose.material3.Badge
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.ElevatedCard
import androidx.compose.material3.FilledTonalIconButton
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.ListItem
import androidx.compose.material3.ListItemDefaults
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.geometry.CornerRadius
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Brush
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.graphicsLayer
import androidx.compose.ui.graphics.vector.ImageVector
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp

data class MarauderCommand(
    val title: String,
    val subtitle: String,
    val command: String,
    val isStop: Boolean = false
)

data class MarauderCategory(
    val id: String,
    val title: String,
    val subtitle: String,
    val icon: ImageVector,
    val commands: List<MarauderCommand>
)

private val marauderCategories = listOf(
    MarauderCategory(
        id = "wifi_sniff",
        title = "WiFi Sniffers",
        subtitle = "Scan APs, Stations & Packets",
        icon = Icons.Rounded.Wifi,
        commands = listOf(
            MarauderCommand("Scan APs", "Discover nearby access points", "scanap"),
            MarauderCommand("Scan Stations", "Discover connected client devices", "scansta"),
            MarauderCommand("Sniff Beacons", "Capture 802.11 beacon frames", "sniffbeacon"),
            MarauderCommand("Sniff Probe Req", "Capture client probe requests", "sniffprobe"),
            MarauderCommand("Sniff Deauth", "Detect deauthentication frames", "sniffdeauth"),
            MarauderCommand("Sniff PMKID", "Capture WPA/WPA2 PMKID hashes", "sniffpmkid"),
            MarauderCommand("Sniff Pwnagotchi", "Detect nearby Pwnagotchi units", "sniffpwn"),
            MarauderCommand("Stop Scan", "Halt active WiFi scanning", "stopscan", isStop = true)
        )
    ),
    MarauderCategory(
        id = "bluetooth",
        title = "Bluetooth",
        subtitle = "BLE Scan, Wardrive & Spam",
        icon = Icons.Rounded.Bluetooth,
        commands = listOf(
            MarauderCommand("BLE Scan", "Scan nearby Bluetooth LE devices", "blescan"),
            MarauderCommand("Sniff BT", "Capture Bluetooth packets", "sniffbt"),
            MarauderCommand("BT Wardrive", "Log BLE devices with GPS", "btwardrive"),
            MarauderCommand("Sour Apple", "iOS BLE advertising test", "sourapple"),
            MarauderCommand("Swift Pair", "Windows Swift Pair BLE test", "swiftpair"),
            MarauderCommand("Samsung BLE", "Samsung Buds BLE popup test", "samsungble"),
            MarauderCommand("Google Fast Pair", "Android Fast Pair BLE test", "googleble"),
            MarauderCommand("Flipper BLE", "Flipper Zero BLE advertisement", "flipperble"),
            MarauderCommand("Stop Bluetooth", "Halt active Bluetooth task", "stopscan", isStop = true)
        )
    ),
    MarauderCategory(
        id = "wifi_attack",
        title = "WiFi Attacks",
        subtitle = "Deauth, Beacon & Probe",
        icon = Icons.Rounded.Bolt,
        commands = listOf(
            MarauderCommand("Deauth Flood", "Send deauth frames to targets", "attack -t deauth"),
            MarauderCommand("Beacon Spam (List)", "Broadcast SSIDs from list", "attack -t beacon -l"),
            MarauderCommand("Beacon Spam (Random)", "Broadcast random SSIDs", "attack -t beacon -r"),
            MarauderCommand("Rick Roll Beacon", "Broadcast Rick Roll SSIDs", "attack -t rickroll"),
            MarauderCommand("Probe Flood", "Send probe request flood", "attack -t probe"),
            MarauderCommand("Stop Attack", "Stop all active attacks", "stopscan", isStop = true)
        )
    ),
    MarauderCategory(
        id = "lists",
        title = "Target Lists",
        subtitle = "View & Clear APs / Stations",
        icon = Icons.Rounded.ListAlt,
        commands = listOf(
            MarauderCommand("List APs", "Show discovered access points", "list -a"),
            MarauderCommand("List Stations", "Show discovered client stations", "list -s"),
            MarauderCommand("List SSIDs", "Show saved SSIDs", "list -c"),
            MarauderCommand("Clear APs", "Clear AP list from memory", "clearlist -a"),
            MarauderCommand("Clear Stations", "Clear station list from memory", "clearlist -s")
        )
    ),
    MarauderCategory(
        id = "gps",
        title = "Wardrive & GPS",
        subtitle = "GPS Data & Wardriving",
        icon = Icons.Rounded.Radar,
        commands = listOf(
            MarauderCommand("GPS Data", "Check live GPS fix & coordinates", "gpsdata"),
            MarauderCommand("Wardrive", "Start WiFi wardriving log", "wardrive"),
            MarauderCommand("Stop Wardrive", "Stop wardriving", "stopscan", isStop = true)
        )
    ),
    MarauderCategory(
        id = "device",
        title = "Device & System",
        subtitle = "Info, Settings, SD & Reboot",
        icon = Icons.Rounded.DeveloperBoard,
        commands = listOf(
            MarauderCommand("Protocol Info", "Firmware & Marauder version", "protocolinfo"),
            MarauderCommand("Settings", "View current board settings", "settings"),
            MarauderCommand("SD Card Info", "Check SD card status", "sd"),
            MarauderCommand("Reboot ESP32", "Restart the Marauder board", "reboot")
        )
    )
)

@Composable
fun Esp32Board3DCard(connected: Boolean) {
    val infiniteTransition = rememberInfiniteTransition(label = "esp3d")
    val floatY by infiniteTransition.animateFloat(
        initialValue = -3f,
        targetValue = 3f,
        animationSpec = infiniteRepeatable(
            animation = tween(2600, easing = FastOutSlowInEasing),
            repeatMode = RepeatMode.Reverse
        ),
        label = "floatY"
    )
    val rotY by infiniteTransition.animateFloat(
        initialValue = -8f,
        targetValue = 8f,
        animationSpec = infiniteRepeatable(
            animation = tween(4200, easing = FastOutSlowInEasing),
            repeatMode = RepeatMode.Reverse
        ),
        label = "rotY"
    )

    val primaryColor = MaterialTheme.colorScheme.primary
    val secondaryColor = MaterialTheme.colorScheme.secondary
    val errorColor = MaterialTheme.colorScheme.error

    ElevatedCard(
        shape = MaterialTheme.shapes.extraLarge,
        colors = CardDefaults.elevatedCardColors(
            containerColor = MaterialTheme.colorScheme.surfaceContainerHigh
        ),
        elevation = CardDefaults.elevatedCardElevation(defaultElevation = 4.dp),
        modifier = Modifier.fillMaxWidth()
    ) {
        Box(
            modifier = Modifier
                .fillMaxWidth()
                .background(
                    Brush.linearGradient(
                        colors = listOf(
                            MaterialTheme.colorScheme.surfaceContainerHigh,
                            MaterialTheme.colorScheme.primaryContainer.copy(alpha = 0.25f)
                        )
                    )
                )
                .padding(16.dp)
        ) {
            Row(
                modifier = Modifier.fillMaxWidth(),
                verticalAlignment = Alignment.CenterVertically,
                horizontalArrangement = Arrangement.SpaceBetween
            ) {
                Column(modifier = Modifier.weight(1f)) {
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Box(
                            modifier = Modifier
                                .size(8.dp)
                                .clip(CircleShape)
                                .background(if (connected) primaryColor else errorColor)
                        )
                        Spacer(Modifier.width(6.dp))
                        Text(
                            text = if (connected) "ESP32 MARAUDER READY" else "ESP32 STANDBY",
                            style = MaterialTheme.typography.labelSmall,
                            color = if (connected) primaryColor else MaterialTheme.colorScheme.onSurfaceVariant
                        )
                    }
                    Spacer(Modifier.height(6.dp))
                    Text(
                        text = "ESP-WROOM-32",
                        style = MaterialTheme.typography.titleLarge,
                        fontWeight = FontWeight.Bold
                    )
                    Text(
                        text = "WiFi • Bluetooth LE • Serial OTG",
                        style = MaterialTheme.typography.bodyMedium,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )
                }

                // 3D-perspective ESP32 DevKit Canvas
                Box(
                    modifier = Modifier
                        .size(width = 128.dp, height = 84.dp)
                        .graphicsLayer {
                            translationY = floatY
                            rotationY = rotY
                            rotationX = 14f
                            cameraDistance = 12f * density
                        },
                    contentAlignment = Alignment.Center
                ) {
                    Canvas(modifier = Modifier.fillMaxSize()) {
                        val w = size.width
                        val h = size.height

                        // 3D PCB shadow/depth edge
                        drawRoundRect(
                            color = Color(0xFF0A1412),
                            topLeft = Offset(6f, 8f),
                            size = Size(w - 8f, h - 10f),
                            cornerRadius = CornerRadius(14f, 14f)
                        )
                        // Main PCB body
                        drawRoundRect(
                            brush = Brush.linearGradient(
                                colors = listOf(Color(0xFF16302B), Color(0xFF0E1F1C))
                            ),
                            topLeft = Offset(2f, 2f),
                            size = Size(w - 8f, h - 10f),
                            cornerRadius = CornerRadius(14f, 14f)
                        )
                        // Gold GPIO pins (top & bottom)
                        val pinCount = 11
                        val startX = 16f
                        val stepX = (w - 36f) / pinCount
                        for (i in 0 until pinCount) {
                            val px = startX + i * stepX
                            drawCircle(
                                color = Color(0xFFE6C15A),
                                radius = 3.2f,
                                center = Offset(px, 10f)
                            )
                            drawCircle(
                                color = Color(0xFFE6C15A),
                                radius = 3.2f,
                                center = Offset(px, h - 16f)
                            )
                        }
                        // Metallic ESP-WROOM-32 RF Shield
                        drawRoundRect(
                            brush = Brush.linearGradient(
                                colors = listOf(Color(0xFFD0D8DC), Color(0xFF8C979C))
                            ),
                            topLeft = Offset(w * 0.24f, h * 0.24f),
                            size = Size(w * 0.44f, h * 0.48f),
                            cornerRadius = CornerRadius(6f, 6f)
                        )
                        // PCB Antenna trace on right
                        drawRoundRect(
                            color = Color(0xFFD4AF37),
                            topLeft = Offset(w * 0.72f, h * 0.28f),
                            size = Size(w * 0.14f, h * 0.38f),
                            cornerRadius = CornerRadius(4f, 4f)
                        )
                        // USB-C port on left
                        drawRoundRect(
                            color = Color(0xFFB0BEC5),
                            topLeft = Offset(0f, h * 0.35f),
                            size = Size(14f, h * 0.26f),
                            cornerRadius = CornerRadius(3f, 3f)
                        )
                        // Status LED
                        drawCircle(
                            color = if (connected) primaryColor else secondaryColor.copy(alpha = 0.4f),
                            radius = 4.5f,
                            center = Offset(w * 0.16f, h * 0.30f)
                        )
                    }
                }
            }
        }
    }
}

@Composable
fun MarauderMenuTab(
    connected: Boolean,
    onSend: (String) -> Unit
) {
    var selectedCategory by remember { mutableStateOf<MarauderCategory?>(null) }

    Column(
        modifier = Modifier.fillMaxSize(),
        verticalArrangement = Arrangement.spacedBy(12.dp)
    ) {
        Esp32Board3DCard(connected = connected)

        AnimatedContent(
            targetState = selectedCategory,
            label = "marauderMenuNav",
            modifier = Modifier.weight(1f)
        ) { category ->
            if (category == null) {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        verticalAlignment = Alignment.CenterVertically,
                        horizontalArrangement = Arrangement.SpaceBetween
                    ) {
                        Text(
                            "Marauder Menu",
                            style = MaterialTheme.typography.titleMedium
                        )
                        Surface(
                            shape = MaterialTheme.shapes.small,
                            color = MaterialTheme.colorScheme.secondaryContainer
                        ) {
                            Text(
                                text = "${marauderCategories.size} Modules",
                                style = MaterialTheme.typography.labelSmall,
                                color = MaterialTheme.colorScheme.onSecondaryContainer,
                                modifier = Modifier.padding(horizontal = 10.dp, vertical = 4.dp)
                            )
                        }
                    }

                    LazyVerticalGrid(
                        columns = GridCells.Fixed(2),
                        horizontalArrangement = Arrangement.spacedBy(10.dp),
                        verticalArrangement = Arrangement.spacedBy(10.dp),
                        contentPadding = PaddingValues(bottom = 8.dp),
                        modifier = Modifier.fillMaxSize()
                    ) {
                        items(marauderCategories) { item ->
                            Card(
                                shape = MaterialTheme.shapes.large,
                                colors = CardDefaults.cardColors(
                                    containerColor = MaterialTheme.colorScheme.surfaceContainer
                                ),
                                modifier = Modifier
                                    .fillMaxWidth()
                                    .clickable { selectedCategory = item }
                            ) {
                                Column(
                                    modifier = Modifier.padding(14.dp),
                                    verticalArrangement = Arrangement.spacedBy(8.dp)
                                ) {
                                    Row(
                                        modifier = Modifier.fillMaxWidth(),
                                        horizontalArrangement = Arrangement.SpaceBetween,
                                        verticalAlignment = Alignment.CenterVertically
                                    ) {
                                        Surface(
                                            shape = MaterialTheme.shapes.medium,
                                            color = MaterialTheme.colorScheme.primaryContainer,
                                            modifier = Modifier.size(40.dp)
                                        ) {
                                            Box(contentAlignment = Alignment.Center) {
                                                Icon(
                                                    imageVector = item.icon,
                                                    contentDescription = item.title,
                                                    tint = MaterialTheme.colorScheme.onPrimaryContainer,
                                                    modifier = Modifier.size(22.dp)
                                                )
                                            }
                                        }
                                        Badge(
                                            containerColor = MaterialTheme.colorScheme.surfaceContainerHighest,
                                            contentColor = MaterialTheme.colorScheme.onSurfaceVariant
                                        ) {
                                            Text("${item.commands.size}")
                                        }
                                    }
                                    Column {
                                        Text(
                                            text = item.title,
                                            style = MaterialTheme.typography.titleMedium,
                                            maxLines = 1,
                                            overflow = TextOverflow.Ellipsis
                                        )
                                        Text(
                                            text = item.subtitle,
                                            style = MaterialTheme.typography.bodyMedium,
                                            color = MaterialTheme.colorScheme.onSurfaceVariant,
                                            maxLines = 2,
                                            overflow = TextOverflow.Ellipsis
                                        )
                                    }
                                }
                            }
                        }
                    }
                }
            } else {
                Column(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        IconButton(onClick = { selectedCategory = null }) {
                            Icon(
                                imageVector = Icons.AutoMirrored.Rounded.ArrowBack,
                                contentDescription = "Back"
                            )
                        }
                        Icon(
                            imageVector = category.icon,
                            contentDescription = null,
                            tint = MaterialTheme.colorScheme.primary,
                            modifier = Modifier.size(20.dp)
                        )
                        Spacer(Modifier.width(8.dp))
                        Text(
                            text = category.title,
                            style = MaterialTheme.typography.titleMedium
                        )
                    }

                    ElevatedCard(
                        shape = MaterialTheme.shapes.large,
                        colors = CardDefaults.elevatedCardColors(
                            containerColor = MaterialTheme.colorScheme.surfaceContainerLow
                        ),
                        modifier = Modifier.fillMaxSize()
                    ) {
                        LazyColumn(modifier = Modifier.fillMaxSize()) {
                            items(category.commands) { cmd ->
                                ListItem(
                                    headlineContent = {
                                        Text(
                                            cmd.title,
                                            fontWeight = FontWeight.Medium
                                        )
                                    },
                                    supportingContent = {
                                        Text(
                                            "${cmd.subtitle} • ${cmd.command}",
                                            fontFamily = FontFamily.Monospace,
                                            maxLines = 1,
                                            overflow = TextOverflow.Ellipsis
                                        )
                                    },
                                    trailingContent = {
                                        FilledTonalIconButton(
                                            onClick = { onSend(cmd.command) },
                                            enabled = connected
                                        ) {
                                            Icon(
                                                imageVector = if (cmd.isStop) Icons.Rounded.StopCircle else Icons.Rounded.PlayArrow,
                                                contentDescription = "Run ${cmd.title}",
                                                tint = if (cmd.isStop) MaterialTheme.colorScheme.error else MaterialTheme.colorScheme.primary
                                            )
                                        }
                                    },
                                    colors = ListItemDefaults.colors(
                                        containerColor = MaterialTheme.colorScheme.surfaceContainerLow
                                    ),
                                    modifier = Modifier.clickable(enabled = connected) {
                                        onSend(cmd.command)
                                    }
                                )
                                HorizontalDivider(
                                    color = MaterialTheme.colorScheme.outlineVariant.copy(alpha = 0.35f)
                                )
                            }
                        }
                    }
                }
            }
        }
    }
}
