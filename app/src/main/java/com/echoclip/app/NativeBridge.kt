package com.echoclip.app

object NativeBridge {
    init { System.loadLibrary("echoclip") }
    external fun nativePush(samples: ShortArray)
    external fun nativeClear()
    external fun nativeExport(seconds: Int): ByteArray?
}
