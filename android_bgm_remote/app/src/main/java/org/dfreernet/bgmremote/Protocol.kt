package org.dfreernet.bgmremote

import java.nio.ByteBuffer
import java.nio.ByteOrder
import java.util.UUID
import javax.crypto.Mac
import javax.crypto.spec.SecretKeySpec
import kotlin.math.abs

/** Wire-compatible with qt_attendant/ble_protocol.cpp. No Android/Qt dependency. */
object Protocol {
    val SERVICE: UUID = uuid(0)
    val CHALLENGE: UUID = uuid(1)
    val AUTH: UUID = uuid(2)
    val COMMAND: UUID = uuid(3)
    val STATUS: UUID = uuid(4)
    val NAMES: UUID = uuid(5)
    val CCC: UUID = UUID.fromString("00002902-0000-1000-8000-00805f9b34fb")
    private fun uuid(suffix: Int) = UUID.fromString("32189cc0-67e2-4e1b-b743-13f88ba8%04x".format(0x3000 + suffix))
    const val POWERED = 1
    const val ENABLED = 2
    const val OWNED = 4
    const val HELD = 8
    const val SUSPENDED = 16
    const val REMOTE = 32
    const val AUTHENTICATED = 64
    const val CAN_RESUME = 128
    enum class Op(val code: Int) { TAKE(1), RETURN(2), MODE(3), SPEED(4), SET_SPEED(5), PAUSE(6), RESUME(7), AXES(8), METADATA(9) }
    data class Status(val flags: Int, val mode: Int, val speed: Int, val x: Int, val y: Int,
                      val axis: Int, val revision: Int, val tick: Long, val generation: Long, val ack: Long) {
        fun has(flag: Int) = flags and flag != 0
    }
    fun key(text: String): ByteArray? = text.trim().takeIf { it.matches(Regex("[0-9a-fA-F]{32}")) }
        ?.chunked(2)?.map { it.toInt(16).toByte() }?.toByteArray()
    private fun tag(key: ByteArray, message: ByteArray, length: Int): ByteArray {
        require(key.size == 16)
        return Mac.getInstance("HmacSHA256").run { init(SecretKeySpec(key, "HmacSHA256")); doFinal(message).copyOf(length) }
    }
    fun clientProof(key: ByteArray, challenge: ByteArray): ByteArray {
        require(challenge.size == 16)
        return tag(key, "dfreernet.bgmble.v1".toByteArray(Charsets.US_ASCII) + challenge, 16)
    }
    fun serverProof(key: ByteArray, challenge: ByteArray): ByteArray {
        require(challenge.size == 16)
        return tag(key, "dfreernet.bgmble.server.v1".toByteArray(Charsets.US_ASCII) + challenge, 16)
    }
    fun command(op: Op, sequence: Long, state: Status, key: ByteArray, challenge: ByteArray,
                x: Int = 0, y: Int = 0, speed: Int = 0): ByteArray {
        require(sequence in 1..0xffffffffL && challenge.size == 16)
        require(x in -100..100 && y in -100..100 && x*x + y*y <= 10201 && speed in 0..100)
        val payload = ByteBuffer.allocate(if (op == Op.AXES) 12 else if (op == Op.SET_SPEED) 11 else 10)
            .order(ByteOrder.LITTLE_ENDIAN)
        payload.put(op.code.toByte()).putInt(sequence.toInt())
        repeat(3) { payload.put((state.tick shr (it * 8)).toByte()) }
        payload.putShort(state.generation.toShort())
        if (op == Op.AXES) payload.put(x.toByte()).put(y.toByte())
        if (op == Op.SET_SPEED) payload.put(speed.toByte())
        val bytes = payload.array()
        return bytes + tag(key, "dfreernet.bgmble.command.v1".toByteArray(Charsets.US_ASCII) + challenge + bytes, 8)
    }
    fun status(data: ByteArray): Status? {
        if (data.size != 20 || data[0].toInt() != 1) return null
        val b = ByteBuffer.wrap(data).order(ByteOrder.LITTLE_ENDIAN)
        fun u8() = b.get().toInt() and 255
        fun u32() = b.int.toLong() and 0xffffffffL
        b.get()
        val flags=u8(); val mode=u8(); val speed=u8(); val x=b.get().toInt(); val y=b.get().toInt()
        val axis=u8(); val revision=u8(); val tick=u32(); val generation=u32(); val ack=u32()
        if (mode !in 1..2 || speed !in 0..100 || abs(x)>100 || abs(y)>100 || x*x+y*y>10201 || (axis!=0 && axis !in 0x20..0x2f)) return null
        return Status(flags,mode,speed,x,y,axis,revision,tick,generation,ack)
    }
    class Reassembly {
        private var data=byteArrayOf()
        private var next=0
        private var count=0
        private var message=0
        private var deadline=0L
        fun reset() { data=byteArrayOf(); next=0; count=0 }
        fun receive(packet: ByteArray, now: Long): ByteArray? {
            if (packet.size !in 5..20) { reset(); return null }
            val id=(packet[0].toInt() and 255) or ((packet[1].toInt() and 255) shl 8)
            val index=packet[2].toInt() and 255; val total=packet[3].toInt() and 255
            if (total==0 || index>=total || (index<total-1 && packet.size!=20)) { reset(); return null }
            if (index==0) { reset(); message=id; count=total; deadline=now+3000 }
            if (now>deadline || id!=message || total!=count || index!=next) { reset(); return null }
            data+=packet.copyOfRange(4,packet.size); next++
            if (next!=count) return null
            return data.also { reset() }
        }
    }
}
