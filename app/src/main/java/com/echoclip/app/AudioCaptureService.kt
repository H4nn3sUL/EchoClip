package com.echoclip.app

import android.app.*
import android.content.*
import android.content.pm.ServiceInfo
import android.media.*
import android.os.*
import androidx.core.app.NotificationCompat
import kotlin.concurrent.thread

class AudioCaptureService : Service() {
    @Volatile private var recording = false
    private var captureThread: Thread? = null
    private var recorder: AudioRecord? = null
    private val channel = "echoclip_capture"

    override fun onCreate() { super.onCreate(); getSystemService(NotificationManager::class.java).createNotificationChannel(NotificationChannel(channel, "EchoClip recording", NotificationManager.IMPORTANCE_LOW)) }
    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        when (intent?.action) {
            ACTION_STOP -> stopCapture()
            ACTION_SAVE -> saveClip()
            else -> startCapture()
        }
        return START_NOT_STICKY
    }
    private fun notification() = NotificationCompat.Builder(this, channel).setSmallIcon(android.R.drawable.ic_btn_speak_now)
        .setContentTitle("EchoClip is listening").setContentText("Audio stays in memory until you save a clip")
        .setOngoing(true).setVisibility(NotificationCompat.VISIBILITY_PUBLIC)
        .addAction(0, "Clip speichern", servicePending(ACTION_SAVE, 2)).build()
    private fun servicePending(action: String, request: Int) = PendingIntent.getService(this, request, Intent(this, AudioCaptureService::class.java).setAction(action), PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE)

    private fun startCapture() {
        if (recording) return
        if (Build.VERSION.SDK_INT >= 29) startForeground(1, notification(), ServiceInfo.FOREGROUND_SERVICE_TYPE_MICROPHONE) else startForeground(1, notification())
        val rate = 16_000
        val minBytes = AudioRecord.getMinBufferSize(rate, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT)
        if (minBytes <= 0) { stopSelf(); return }
        val size = maxOf(minBytes, 4096)
        val audio = AudioRecord(MediaRecorder.AudioSource.MIC, rate, AudioFormat.CHANNEL_IN_MONO, AudioFormat.ENCODING_PCM_16BIT, size)
        if (audio.state != AudioRecord.STATE_INITIALIZED) { audio.release(); stopSelf(); return }
        recorder = audio; recording = true; NativeBridge.nativeClear(); audio.startRecording()
        getSharedPreferences("settings", MODE_PRIVATE).edit().putBoolean("active", true).apply()
        captureThread = thread(name = "EchoClipCapture") {
            val chunk = ShortArray(size / 2)
            var meterTicks = 0
            while (recording) {
                val n = audio.read(chunk, 0, chunk.size, AudioRecord.READ_BLOCKING)
                if (n > 0) {
                    NativeBridge.nativePush(if (n == chunk.size) chunk.copyOf() else chunk.copyOf(n))
                    var sum = 0.0
                    for (i in 0 until n) { val sample = chunk[i].toDouble() / Short.MAX_VALUE; sum += sample * sample }
                    if (++meterTicks % 4 == 0) getSharedPreferences("settings", MODE_PRIVATE).edit().putFloat("input_level", kotlin.math.sqrt(sum / n).toFloat()).apply()
                }
            }
        }
    }
    private fun saveClip() {
        val seconds = getSharedPreferences("settings", MODE_PRIVATE).getInt("seconds", 60)
        val uri = ClipStore.save(this, seconds)
        if (uri != null) { (getSystemService(VIBRATOR_SERVICE) as Vibrator).vibrate(VibrationEffect.createPredefined(VibrationEffect.EFFECT_CLICK)) }
    }
    private fun stopCapture() { recording = false; getSharedPreferences("settings", MODE_PRIVATE).edit().putBoolean("active", false).apply(); runCatching { recorder?.stop() }; captureThread?.join(500); recorder?.release(); recorder = null; stopForeground(STOP_FOREGROUND_REMOVE); stopSelf() }
    override fun onDestroy() { recording = false; getSharedPreferences("settings", MODE_PRIVATE).edit().putBoolean("active", false).apply(); runCatching { recorder?.stop() }; runCatching { captureThread?.join(500) }; recorder?.release(); recorder = null; super.onDestroy() }
    override fun onBind(intent: Intent?) = null
    companion object { const val ACTION_SAVE = "com.echoclip.SAVE"; const val ACTION_STOP = "com.echoclip.STOP" }
}
