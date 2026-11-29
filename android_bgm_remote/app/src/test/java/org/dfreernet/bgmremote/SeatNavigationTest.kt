package org.dfreernet.bgmremote
import org.junit.Assert.*
import org.junit.Test
class SeatNavigationTest {
    @Test fun selectionNeedsFreshFeedbackAndNeutralGap() {
        val n=SeatNavigation(); assertTrue(n.start(1,0x20,0)); assertEquals(100,n.x)
        n.confirm(0x21,50); n.tick(175); assertEquals(100,n.x); n.tick(250); assertEquals(0,n.x); assertTrue(n.busy)
        n.tick(350); assertFalse(n.busy); assertFalse(n.failed)
    }
    @Test fun clampedEndpointWrapsByConfirmedOppositeSteps() {
        val n=SeatNavigation(); n.start(1,0x22,0); n.confirm(0x22,50); n.tick(250); n.tick(350)
        assertEquals(-100,n.x)
        n.confirm(0x21,400); n.tick(600); n.tick(700); assertEquals(-100,n.x)
        n.confirm(0x20,750); n.tick(950); n.tick(1050)
        n.confirm(0x20,1100); n.tick(1300); n.tick(1400)
        assertFalse(n.busy); assertFalse(n.failed); assertEquals(0,n.x)
    }
    @Test fun lossOrConflictingFeedbackStopsWithoutVerticalInput() {
        val n=SeatNavigation(); n.start(-1,0x20,0); n.tick(1000); assertTrue(n.failed); assertEquals(0,n.x)
        n.start(1,0x20,2000); n.confirm(0x21,2050); n.confirm(0x22,2100); assertTrue(n.failed); assertFalse(n.busy)
        n.start(-1,0,3000); n.cancel(); assertFalse(n.busy); assertEquals(0,n.x)
    }
}
