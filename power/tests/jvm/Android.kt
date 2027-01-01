package android.os

object Build { var DEVICE = "marble" }
class PowerManagerInternal {
    companion object {
        const val MODE_APP_START = 19
        const val MODE_UI_ANIMATION = 20
        const val MODE_SYSTEM_UI = 21
        const val MODE_FLING = 22
    }
    val boosts = mutableListOf<Int>()
    val calls = mutableListOf<Pair<Int, Boolean>>()
    fun setPowerModeChecked(mode: Int, on: Boolean): Boolean {
        calls.add(mode to on)
        return mode < 19
    }
    fun setPowerBoost(boost: Int, duration: Int) {
        check(duration == 500)
        boosts.add(boost)
    }
}
