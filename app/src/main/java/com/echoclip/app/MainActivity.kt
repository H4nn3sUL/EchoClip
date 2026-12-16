package com.echoclip.app

import android.Manifest
import android.content.*
import android.content.pm.PackageManager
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
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.*
import androidx.core.content.ContextCompat

class MainActivity : ComponentActivity() {
    private val captureActive = mutableStateOf(false)
    private val micPermission = registerForActivityResult(ActivityResultContracts.RequestPermission()) { allowed -> if (allowed) { startCapture(); captureActive.value = true; getSharedPreferences("settings", MODE_PRIVATE).edit().putBoolean("active", true).apply(); } }
    private val notificationPermission = registerForActivityResult(ActivityResultContracts.RequestPermission()) { }
    override fun onCreate(savedInstanceState: Bundle?) { super.onCreate(savedInstanceState); captureActive.value = getSharedPreferences("settings", MODE_PRIVATE).getBoolean("active", false); window.statusBarColor = android.graphics.Color.BLACK; window.navigationBarColor = android.graphics.Color.BLACK
        setContent { EchoClipScreen() } }
    private fun startCapture() {
        val i = Intent(this, AudioCaptureService::class.java)
        ContextCompat.startForegroundService(this, i)
    }
    @Composable private fun EchoClipScreen() {
        val prefs = getSharedPreferences("settings", MODE_PRIVATE)
        var seconds by remember { mutableIntStateOf(prefs.getInt("seconds", 60)) }
        var active by captureActive
        var clips by remember { mutableStateOf(ClipStore.list(this)) }
        var playing by remember { mutableStateOf<android.media.MediaPlayer?>(null) }
        var renameTarget by remember { mutableStateOf<Uri?>(null) }
        var renameText by remember { mutableStateOf("") }
        val dark = darkColorScheme(primary = Color(0xFFFF3B30), background = Color.Black, surface = Color(0xFF121212), onSurface = Color.White)
        MaterialTheme(colorScheme = dark) {
            Column(Modifier.fillMaxSize().background(Color.Black).padding(20.dp), verticalArrangement = Arrangement.spacedBy(14.dp)) {
                Text("EchoClip", fontSize = 28.sp, color = Color.White)
                Text("Audio stays in memory until you save it.", color = Color.LightGray)
                LaunchedEffect(Unit) { if (Build.VERSION.SDK_INT >= 33 && ContextCompat.checkSelfPermission(this@MainActivity, Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED) notificationPermission.launch(Manifest.permission.POST_NOTIFICATIONS) }
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) { listOf(15, 30, 60).forEach { n -> FilterChip(selected = seconds == n, onClick = { seconds = n; prefs.edit().putInt("seconds", n).apply() }, label = { Text("${n}s") }) } }
                Button(onClick = {
                    if (!active) {
                        if (ContextCompat.checkSelfPermission(this@MainActivity, Manifest.permission.RECORD_AUDIO) == PackageManager.PERMISSION_GRANTED) { startCapture(); active = true; getSharedPreferences("settings", MODE_PRIVATE).edit().putBoolean("active", true).apply() }
                        else micPermission.launch(Manifest.permission.RECORD_AUDIO)
                    } else { startService(Intent(this@MainActivity, AudioCaptureService::class.java).setAction(AudioCaptureService.ACTION_STOP)); active = false }
                }, colors = ButtonDefaults.buttonColors(containerColor = Color(0xFFFF3B30)), modifier = Modifier.fillMaxWidth().height(64.dp), shape = RoundedCornerShape(14.dp)) { Text(if (active) "STOP CAPTURE" else "START CAPTURE", color = Color.White) }
                Button(onClick = {
                    val uri = ClipStore.save(this@MainActivity, seconds)
                    if (uri != null) clips = ClipStore.list(this@MainActivity)
                }, enabled = active, modifier = Modifier.fillMaxWidth().height(56.dp)) { Text("CLIP NOW · ${seconds}s") }
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    OutlinedButton(onClick = { batterySettings() }) { Text("Battery settings") }
                    Text("HyperOS: enable Autostart and set Battery saver to No restrictions in app settings.", color = Color.LightGray, fontSize = 12.sp, modifier = Modifier.weight(1f).align(Alignment.CenterVertically))
                }
                Text("Saved clips", color = Color.White, fontSize = 20.sp)
                LazyColumn(verticalArrangement = Arrangement.spacedBy(8.dp)) {
                    items(clips) { uri ->
                        Row(Modifier.fillMaxWidth().background(Color(0xFF121212), RoundedCornerShape(10.dp)).padding(8.dp), verticalAlignment = Alignment.CenterVertically) {
                            Text(uri.lastPathSegment ?: "MP3 clip", color = Color.White, modifier = Modifier.weight(1f))
                            TextButton(onClick = { runCatching { playing?.release(); playing = ClipStore.player(this@MainActivity, uri).also { it.start() } } }) { Text("Play") }
                            TextButton(onClick = { share(uri) }) { Text("Share") }
                            TextButton(onClick = { renameTarget = uri; renameText = "Clip.mp3" }) { Text("Rename") }
                        }
                    }
                }
            }
            if (renameTarget != null) AlertDialog(
                onDismissRequest = { renameTarget = null },
                title = { Text("Rename clip") },
                text = { OutlinedTextField(value = renameText, onValueChange = { renameText = it }, singleLine = true, label = { Text("Filename") }) },
                confirmButton = { TextButton(onClick = { renameTarget?.let { rename(it, renameText) }; renameTarget = null; clips = ClipStore.list(this@MainActivity) }) { Text("Save") } },
                dismissButton = { TextButton(onClick = { renameTarget = null }) { Text("Cancel") } }
            )
        }
    }
    private fun batterySettings() {
        val pm = getSystemService(POWER_SERVICE) as PowerManager
        if (!pm.isIgnoringBatteryOptimizations(packageName)) startActivity(Intent(Settings.ACTION_REQUEST_IGNORE_BATTERY_OPTIMIZATIONS, Uri.parse("package:$packageName")))
        else startActivity(Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:$packageName")))
    }
    private fun share(uri: Uri) { startActivity(Intent.createChooser(Intent(Intent.ACTION_SEND).setType("audio/mpeg").putExtra(Intent.EXTRA_STREAM, uri).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION), "Share clip")) }
    private fun rename(uri: Uri, entered: String) {
        val base = entered.trim().removeSuffix(".mp3").take(100)
        if (base.isBlank()) return
        contentResolver.update(uri, android.content.ContentValues().apply { put(android.provider.MediaStore.Audio.Media.DISPLAY_NAME, "$base.mp3") }, null, null)
    }
    override fun onDestroy() { runCatching { } ; super.onDestroy() }
}
