package com.echoclip.app

import android.content.ContentUris
import android.content.ContentValues
import android.content.Context
import android.media.MediaPlayer
import android.net.Uri
import android.os.Environment
import android.provider.MediaStore
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

object ClipStore {
    fun save(context: Context, seconds: Int): Uri? {
        val bytes = NativeBridge.nativeExport(seconds) ?: return null
        val waveform = NativeBridge.nativeWaveform(seconds, 96).joinToString(",")
        val stamp = SimpleDateFormat("yyyy-MM-dd_HH-mm-ss", Locale.US).format(Date())
        val values = ContentValues().apply {
            put(MediaStore.Audio.Media.DISPLAY_NAME, "Clip_$stamp.mp3")
            put(MediaStore.Audio.Media.MIME_TYPE, "audio/mpeg")
            put(MediaStore.Audio.Media.RELATIVE_PATH, Environment.DIRECTORY_MUSIC + "/EchoClip")
            put(MediaStore.Audio.Media.IS_PENDING, 1)
        }
        val resolver = context.contentResolver
        val uri = resolver.insert(MediaStore.Audio.Media.EXTERNAL_CONTENT_URI, values) ?: return null
        return try {
            resolver.openOutputStream(uri)?.use { it.write(bytes) } ?: error("Cannot open clip output")
            values.clear(); values.put(MediaStore.Audio.Media.IS_PENDING, 0)
            resolver.update(uri, values, null, null)
            context.getSharedPreferences("clip_waveforms", Context.MODE_PRIVATE).edit().putString(uri.lastPathSegment, waveform).apply()
            uri
        } catch (e: Exception) { resolver.delete(uri, null, null); null }
    }

    fun list(context: Context): List<Uri> {
        val result = mutableListOf<Uri>()
        val collection = MediaStore.Audio.Media.EXTERNAL_CONTENT_URI
        context.contentResolver.query(collection, arrayOf(MediaStore.Audio.Media._ID),
            "${MediaStore.Audio.Media.RELATIVE_PATH}=?", arrayOf("Music/EchoClip/"), "${MediaStore.Audio.Media.DATE_ADDED} DESC")?.use { c ->
            val idCol = c.getColumnIndexOrThrow(MediaStore.Audio.Media._ID)
            while (c.moveToNext()) result += ContentUris.withAppendedId(collection, c.getLong(idCol))
        }
        return result
    }
    fun player(context: Context, uri: Uri): MediaPlayer = MediaPlayer().apply { setDataSource(context, uri); prepare() }
    fun waveform(context: Context, uri: Uri): List<Float> = context.getSharedPreferences("clip_waveforms", Context.MODE_PRIVATE)
        .getString(uri.lastPathSegment, null)?.split(",")?.mapNotNull { it.toFloatOrNull() } ?: emptyList()
}
