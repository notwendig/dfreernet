package org.dfreernet.bgmremote

import kotlin.math.hypot
import kotlin.math.roundToInt

internal class JoystickGesture {
    private var pointerId: Int? = null
    var x = 0
        private set
    var y = 0
        private set

    fun start(id: Int, dx: Float, dy: Float, radius: Float): Boolean {
        cancel()
        if (!(radius > 0 && hypot(dx, dy) <= radius)) return false
        pointerId = id
        move(id, dx, dy, radius)
        return true
    }

    fun move(id: Int, dx: Float, dy: Float, radius: Float) {
        if (pointerId != id) return
        if (!(radius > 0) || !dx.isFinite() || !dy.isFinite()) {
            cancel()
            return
        }
        val scale = 100f / maxOf(radius, hypot(dx, dy))
        x = (dx * scale).roundToInt().coerceIn(-100, 100)
        y = (dy * scale).roundToInt().coerceIn(-100, 100)
    }

    fun cancel() {
        pointerId = null
        x = 0
        y = 0
    }
}
