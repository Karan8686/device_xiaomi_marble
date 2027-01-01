package com.android.server.axdragonite

import android.os.Build
import com.android.server.LocalServices

class AxDragoniteImpl {
    companion object { const val TAG = "test" }
    val mManagerHandler = Scheduler()
    fun logDebug(tag: String, message: String) {}
}
class Scheduler {
    val pending = mutableListOf<Runnable>()
    fun postDelayed(task: Runnable, delay: Long): Boolean {
        check(delay in 1L..5000L)
        pending.add(task)
        return true
    }
    fun removeCallbacks(task: Runnable) { pending.remove(task) }
}
object AxSceneTable {
    data class PowerHints(val axPowerMode: Int, val fallbackBoosts: List<Int>,
                          val fallbackModes: List<Int>)
    fun getPowerHints(spec: String) = when (spec) {
        "launch" -> PowerHints(19, listOf(1), listOf(5, 6))
        "animation" -> PowerHints(20, listOf(1), listOf(6))
        "shade" -> PowerHints(21, listOf(1, 2), emptyList())
        "fling" -> PowerHints(22, listOf(1), listOf(6))
        "bench" -> PowerHints(23, emptyList(), listOf(2, 6))
        else -> null
    }
}
fun main() {
    val pm = LocalServices.pm
    for (scene in listOf("launch", "animation", "shade", "fling")) {
        val host = AxDragoniteImpl()
        val ext = AxDragoniteExt(host)
        ext.init()
        val expected = AxSceneTable.getPowerHints(scene)!!
        repeat(2) {
            pm.boosts.clear()
            val handle = ext.acquireBoost(scene)
            check(pm.boosts == expected.fallbackBoosts) { "Missing or duplicate fallback for $scene" }
            ext.releaseBoost(handle)
            ext.releaseBoost(handle)
            check(host.mManagerHandler.pending.isEmpty())
        }
    }
    val host = AxDragoniteImpl()
    val ext = AxDragoniteExt(host)
    ext.init()
    pm.calls.clear()
    val lost = ext.acquireBoost("launch")
    val timer = host.mManagerHandler.pending.single()
    val other = ext.acquireBoost("fling")
    timer.run()
    check((5 to false) in pm.calls && (6 to false) !in pm.calls)
    ext.releaseBoost(lost)
    ext.releaseBoost(other)
    check(pm.calls.count { it == (6 to false) } == 1)
    pm.boosts.clear()
    ext.acquireBoost("bench")
    check(pm.boosts.isEmpty() && (2 to true) !in pm.calls)
    Build.DEVICE = "sibling"
    AxDragoniteExt(AxDragoniteImpl()).apply { init(); acquireBoost("fling") }
    check(pm.boosts.isEmpty())
    println("AxDragonite fallback tests passed")
}
