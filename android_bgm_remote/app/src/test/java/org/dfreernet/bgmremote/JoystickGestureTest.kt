package org.dfreernet.bgmremote

import org.junit.Assert.*
import org.junit.Test
import kotlin.math.hypot

class JoystickGestureTest {
    @Test fun outsideStartStaysNeutralWhenMovedInside() {
        val gesture = JoystickGesture()
        for ((x, y) in listOf(101f to 0f, 0f to -101f, 80f to 80f)) {
            assertFalse(gesture.start(3, x, y, 100f))
            gesture.move(3, 0f, 60f, 100f)
            assertEquals(0, gesture.x)
            assertEquals(0, gesture.y)
        }
        assertTrue(gesture.start(3, 0f, 100f, 100f))
        assertEquals(100, gesture.y)
    }

    @Test fun onlyStartingPointerMovesAndCancelRequiresFreshStart() {
        val gesture = JoystickGesture()
        assertTrue(gesture.start(3, 0f, 60f, 100f))
        gesture.move(4, 90f, -90f, 100f)
        assertEquals(0, gesture.x)
        assertEquals(60, gesture.y)
        gesture.move(3, 90f, 90f, 100f)
        assertEquals(71, gesture.x)
        assertEquals(100.0, hypot(gesture.x.toDouble(), gesture.y.toDouble()), 1.0)
        gesture.cancel()
        gesture.move(3, 0f, 60f, 100f)
        assertEquals(0, gesture.x)
        assertEquals(0, gesture.y)
    }
}
