package com.echoclip.app

import android.Manifest
import android.content.*
import android.content.pm.PackageManager
import android.media.MediaPlayer
import android.net.Uri
import android.os.*
import android.provider.Settings
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.*
import androidx.compose.foundation.layout.*
import androidx.compose.foundation.lazy.*
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.*
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.*
import androidx.core.content.ContextCompat
import kotlinx.coroutines.delay

class MainActivity : ComponentActivity() {
    private val captureActive = mutableStateOf(false)
    private val micPermission = registerForActivityResult(ActivityResultContracts.RequestPermission()) { allowed -> if (allowed) startCapture() }
    private val notificationPermission = registerForActivityResult(ActivityResultContracts.RequestPermission()) { }
    override fun onCreate(savedInstanceState: Bundle?) { super.onCreate(savedInstanceState); captureActive.value = getSharedPreferences("settings", MODE_PRIVATE).getBoolean("active", false); window.statusBarColor = android.graphics.Color.BLACK; window.navigationBarColor = android.graphics.Color.BLACK; setContent { EchoClipScreen() } }
    private fun startCapture() { ContextCompat.startForegroundService(this, Intent(this, AudioCaptureService::class.java)); captureActive.value = true }

    @Composable private fun EchoClipScreen() {
        val prefs = getSharedPreferences("settings", MODE_PRIVATE)
        var seconds by remember { mutableIntStateOf(prefs.getInt("seconds", 60)) }
        var active by captureActive
        var clips by remember { mutableStateOf(ClipStore.list(this)) }
        var player by remember { mutableStateOf<MediaPlayer?>(null) }
        var playingUri by remember { mutableStateOf<Uri?>(null) }
        var isPlaying by remember { mutableStateOf(false) }
        var progress by remember { mutableFloatStateOf(0f) }
        var duration by remember { mutableLongStateOf(1L) }
        var level by remember { mutableFloatStateOf(0f) }
        var buffered by remember { mutableIntStateOf(0) }
        var renameTarget by remember { mutableStateOf<Uri?>(null) }
        var renameText by remember { mutableStateOf("") }
        var setup by remember { mutableStateOf(!prefs.getBoolean("setup_done", false)) }
        val dark = darkColorScheme(primary = Color(0xFFFF453A), background = Color(0xFF080808), surface = Color(0xFF171719), onSurface = Color.White)
        LaunchedEffect(Unit) { if (Build.VERSION.SDK_INT >= 33 && ContextCompat.checkSelfPermission(this@MainActivity, Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED) notificationPermission.launch(Manifest.permission.POST_NOTIFICATIONS) }
        LaunchedEffect(active, isPlaying) {
            while (true) {
                level = prefs.getFloat("input_level", 0f)
                buffered = NativeBridge.nativeBufferedSamples()
                if (isPlaying) player?.let { progress = it.currentPosition.toFloat(); duration = it.duration.coerceAtLeast(1).toLong() }
                delay(250)
            }
        }
        MaterialTheme(colorScheme = dark) {
            Column(Modifier.fillMaxSize().background(dark.background).verticalScroll(rememberScrollState()).padding(horizontal = 24.dp, vertical = 28.dp), horizontalAlignment = Alignment.CenterHorizontally, verticalArrangement = Arrangement.spacedBy(18.dp)) {
                Text("EchoClip", fontSize = 32.sp, color = Color.White)
                Text("Instant audio replay · private by design", color = Color.LightGray)
                Card(Modifier.fillMaxWidth(), colors = CardDefaults.cardColors(containerColor = dark.surface), shape = RoundedCornerShape(22.dp)) {
                    Column(Modifier.padding(20.dp), verticalArrangement = Arrangement.spacedBy(12.dp)) {
                        Text(if (active) "Listening" else "Ready when you are", style = MaterialTheme.typography.titleLarge, color = Color.White)
                        Text("16 kHz · 16-bit · Mono PCM · 64 kbps MP3", color = Color.LightGray, fontSize = 13.sp)
                        Text("RAM buffer: ${"%.1f".format(buffered / 16000f)} / 60 sec · 1.83 MiB max", color = Color.LightGray, fontSize = 13.sp)
                        LinearProgressIndicator(progress = { (buffered / 960000f).coerceIn(0f, 1f) }, Modifier.fillMaxWidth(), color = Color(0xFFFF453A), trackColor = Color.DarkGray)
                        Text("Microphone level", color = Color.LightGray, fontSize = 13.sp)
                        LinearProgressIndicator(progress = { level.coerceIn(0f, 1f) }, Modifier.fillMaxWidth().height(8.dp).clip(RoundedCornerShape(9.dp)), color = Color(0xFFFF453A), trackColor = Color.DarkGray)
                        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.spacedBy(8.dp)) { listOf(15, 30, 60).forEach { n -> FilterChip(seconds == n, { seconds = n; prefs.edit().putInt("seconds", n).apply() }, label = { Text("${n}s") }) } }
                        Button(onClick = {
                            if (!active && ContextCompat.checkSelfPermission(this@MainActivity, Manifest.permission.RECORD_AUDIO) != PackageManager.PERMISSION_GRANTED) micPermission.launch(Manifest.permission.RECORD_AUDIO)
                            else if (!active) startCapture() else { startService(Intent(this@MainActivity, AudioCaptureService::class.java).setAction(AudioCaptureService.ACTION_STOP)); active = false }
                        }, Modifier.fillMaxWidth().height(56.dp), colors = ButtonDefaults.buttonColors(containerColor = Color(0xFFFF453A)), shape = RoundedCornerShape(16.dp)) { Text(if (active) "STOP CAPTURE" else "START CAPTURE") }
                        Button(onClick = { ClipStore.save(this@MainActivity, seconds)?.let { clips = ClipStore.list(this@MainActivity) } }, Modifier.fillMaxWidth().height(52.dp), enabled = active) { Text("SAVE LAST ${seconds} SECONDS") }
                    }
                }
                if (playingUri != null) Card(Modifier.fillMaxWidth(), colors = CardDefaults.cardColors(containerColor = dark.surface), shape = RoundedCornerShape(20.dp)) {
                    Column(Modifier.padding(16.dp)) {
                        Text("Now playing", color = Color.White)
                        Waveform(ClipStore.waveform(this@MainActivity, playingUri!!), progress / duration)
                        Slider(value = (progress / duration).coerceIn(0f, 1f), onValueChange = { progress = it * duration }, onValueChangeFinished = { player?.seekTo(progress.toInt()) })
                        Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween) { Text(time(progress.toLong()), color = Color.LightGray); Text(time(duration), color = Color.LightGray) }
                        TextButton(onClick = { if (isPlaying) player?.pause() else player?.start(); isPlaying = !isPlaying }) { Text(if (isPlaying) "Pause" else "Play") }
                    }
                }
                Row(Modifier.fillMaxWidth(), horizontalArrangement = Arrangement.SpaceBetween, verticalAlignment = Alignment.CenterVertically) {
                    Text("Saved clips", color = Color.White, fontSize = 21.sp)
                    TextButton(onClick = { openFolder() }) { Text("Open folder") }
                }
                clips.forEach { uri ->
                    Card(Modifier.fillMaxWidth(), colors = CardDefaults.cardColors(containerColor = dark.surface), shape = RoundedCornerShape(16.dp)) {
                        Row(Modifier.padding(8.dp), verticalAlignment = Alignment.CenterVertically) {
                            Text(uri.lastPathSegment ?: "MP3 clip", Modifier.weight(1f), color = Color.White, maxLines = 1, fontSize = 12.sp)
                            TextButton(onClick = { runCatching { player?.release(); player = ClipStore.player(this@MainActivity, uri).also { it.setOnCompletionListener { isPlaying = false }; it.start() }; playingUri = uri; duration = player?.duration?.coerceAtLeast(1)?.toLong() ?: 1L; progress = 0f; isPlaying = true } }) { Text("Play") }
                            TextButton(onClick = { share(uri) }) { Text("Share") }
                            TextButton(onClick = { renameTarget = uri; renameText = "Clip.mp3" }) { Text("⋯") }
                        }
                    }
                }
                Text("Audio is kept in RAM until you save it. No network access.", color = Color.Gray, fontSize = 12.sp)
            }
            if (setup) AlertDialog(onDismissRequest = { setup = false; prefs.edit().putBoolean("setup_done", true).apply() }, title = { Text("Welcome to EchoClip") }, text = { Text("Allow microphone access to start replay capture. For longer background sessions on Xiaomi HyperOS, enable Autostart and choose No restrictions under Battery settings. You can change these options later.") }, confirmButton = { TextButton(onClick = { setup = false; prefs.edit().putBoolean("setup_done", true).apply(); batterySettings() }) { Text("Battery setup") } }, dismissButton = { TextButton(onClick = { setup = false; prefs.edit().putBoolean("setup_done", true).apply() }) { Text("Continue") } })
            if (renameTarget != null) AlertDialog(onDismissRequest = { renameTarget = null }, title = { Text("Rename clip") }, text = { OutlinedTextField(renameText, { renameText = it }, singleLine = true) }, confirmButton = { TextButton(onClick = { renameTarget?.let { rename(it, renameText) }; renameTarget = null; clips = ClipStore.list(this@MainActivity) }) { Text("Save") } }, dismissButton = { TextButton(onClick = { renameTarget = null }) { Text("Cancel") } })
        }
    }
    @Composable private fun Waveform(values: List<Float>, position: Float) {
        Row(Modifier.fillMaxWidth().height(54.dp), horizontalArrangement = Arrangement.spacedBy(2.dp), verticalAlignment = Alignment.CenterVertically) {
            val bars = if (values.isEmpty()) List(48) { 0.12f } else values
            bars.forEachIndexed { index, amp -> Box(Modifier.weight(1f).fillMaxHeight((0.12f + amp.coerceIn(0f, 1f) * 0.88f)).clip(RoundedCornerShape(2.dp)).background(if (index.toFloat() / bars.size <= position) Color(0xFFFF453A) else Color(0xFF55555A))) }
        }
    }
    private fun time(ms: Long) = "%d:%02d".format(ms / 60000, ms / 1000 % 60)
    private fun openFolder() { val intent = Intent(Intent.ACTION_VIEW).setDataAndType(Uri.parse("content://com.android.externalstorage.documents/document/primary%3AMusic%2FEchoClip"), "vnd.android.document/directory").addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION); runCatching { startActivity(intent) }.onFailure { startActivity(Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:$packageName"))) } }
    private fun batterySettings() { val pm = getSystemService(POWER_SERVICE) as PowerManager; startActivity(if (!pm.isIgnoringBatteryOptimizations(packageName)) Intent(Settings.ACTION_REQUEST_IGNORE_BATTERY_OPTIMIZATIONS, Uri.parse("package:$packageName")) else Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:$packageName"))) }
    private fun share(uri: Uri) { startActivity(Intent.createChooser(Intent(Intent.ACTION_SEND).setType("audio/mpeg").putExtra(Intent.EXTRA_STREAM, uri).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION), "Share clip")) }
    private fun rename(uri: Uri, entered: String) { val name = entered.trim().removeSuffix(".mp3").take(100); if (name.isNotBlank()) contentResolver.update(uri, android.content.ContentValues().apply { put(android.provider.MediaStore.Audio.Media.DISPLAY_NAME, "$name.mp3") }, null, null) }
}
