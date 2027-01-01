package com.android.server

object LocalServices {
    val pm = android.os.PowerManagerInternal()
    fun <T> getService(type: Class<T>): T = type.cast(pm)
}
