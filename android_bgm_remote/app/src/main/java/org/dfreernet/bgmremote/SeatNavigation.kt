package org.dfreernet.bgmremote

/** Confirmed X-only navigation, matching the Linux seating navigation state machine. */
class SeatNavigation {
    var busy=false; private set
    var failed=false; private set
    private var pulsing=false
    private var acknowledged=false
    private var wrapping=false
    private var direction=0
    private var previous=0
    private var reply=0
    private var pulseEnd=0L
    private var deadline=0L
    private var gapEnd=0L
    private var totalEnd=0L
    private val visited=mutableSetOf<Int>()
    val x get()=if (busy && pulsing) direction*100 else 0
    fun cancel() { busy=false; failed=false; pulsing=false; acknowledged=false; wrapping=false; direction=0; visited.clear() }
    private fun fail() { cancel(); failed=true }
    private fun pulse(now: Long) { pulsing=true; acknowledged=false; reply=0; pulseEnd=now+250; deadline=now+1000 }
    fun start(direction: Int, current: Int, now: Long): Boolean {
        if (busy || direction !in listOf(-1,1)) return false
        cancel(); busy=true; this.direction=direction; previous=current; totalEnd=now+20000; pulse(now); return true
    }
    fun confirm(axis: Int, now: Long) {
        if (!busy || axis !in 0x20..0x2f) return
        if (now>=deadline || now>=totalEnd || (acknowledged && reply!=axis)) { fail(); return }
        acknowledged=true; reply=axis
    }
    fun tick(now: Long) {
        if (!busy) return
        if (now>=totalEnd || (!acknowledged && now>=deadline)) { fail(); return }
        if (pulsing) { if (now>=pulseEnd) { pulsing=false; gapEnd=now+100 }; return }
        if (!acknowledged || now<gapEnd) return
        if (!wrapping) {
            if (previous==0 || reply!=previous) { cancel(); return }
            wrapping=true; direction=-direction; visited.add(previous); pulse(now); return
        }
        if (reply==previous) { cancel(); return }
        if (reply in visited || visited.size>=16) { fail(); return }
        visited.add(reply); previous=reply; pulse(now)
    }
}
