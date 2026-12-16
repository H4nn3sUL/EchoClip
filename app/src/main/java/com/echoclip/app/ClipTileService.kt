package com.echoclip.app

import android.widget.Toast
import android.service.quicksettings.Tile
import android.service.quicksettings.TileService

class ClipTileService : TileService() {
    override fun onStartListening() { qsTile?.apply { label = "Save EchoClip"; state = Tile.STATE_ACTIVE; updateTile() } }
    override fun onClick() {
        super.onClick()
        val active = getSharedPreferences("settings", MODE_PRIVATE).getBoolean("active", false)
        if (!active) { Toast.makeText(this, "Start EchoClip before saving", Toast.LENGTH_SHORT).show(); return }
        val seconds = getSharedPreferences("settings", MODE_PRIVATE).getInt("seconds", 60)
        if (ClipStore.save(this, seconds) == null) Toast.makeText(this, "No audio available yet", Toast.LENGTH_SHORT).show()
    }
}
