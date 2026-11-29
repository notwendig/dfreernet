package org.dfreernet.bgmremote
import org.junit.Assert.*
import org.junit.Test
class ProtocolTest {
    private fun hex(s: String)=s.chunked(2).map{it.toInt(16).toByte()}.toByteArray()
    private val key=hex("00112233445566778899aabbccddeeff")
    private val challenge=ByteArray(16){it.toByte()}
    @Test fun crossLanguageWireVectors() {
        assertArrayEquals(hex("105e4980b1b7a26a880a04b2ad91e4c1"),Protocol.clientProof(key,challenge))
        assertArrayEquals(hex("1bd3c010a129b359f87e35236d6a6e84"),Protocol.serverProof(key,challenge))
        val s=Protocol.status(hex("01ef0214b9472ffeefcdab004523010078563412"))!!
        assertEquals(-71,s.x); assertEquals(71,s.y); assertTrue(s.has(Protocol.CAN_RESUME))
        assertEquals(0x12345L,s.generation); assertEquals(0x12345678L,s.ack)
        assertArrayEquals(hex("0878563412efcdab4523b947f622656fe4a7d815"),Protocol.command(Protocol.Op.AXES,0x12345678,s,key,challenge,-71,71))
    }
    @Test fun rejectsMalformedStatusAndKeys() {
        val status=hex("01ef0214b9472ffeefcdab004523010078563412")
        assertNull(Protocol.status(status.copyOf(19)))
        for((index,value) in listOf(0 to 2,2 to 3,3 to 101,4 to 101,6 to 0x30)) {
            val invalid=status.clone(); invalid[index]=value.toByte(); assertNull(Protocol.status(invalid))
        }
        assertNull(Protocol.key("0011")); assertNull(Protocol.key("x".repeat(32)))
        assertArrayEquals(key,Protocol.key("00112233445566778899AABBCCDDEEFF"))
        val s=Protocol.status(status)!!
        for((x,y) in listOf(100 to 100,Int.MIN_VALUE to 0,101 to 0)) {
            assertThrows(IllegalArgumentException::class.java){Protocol.command(Protocol.Op.AXES,1,s,key,challenge,x,y)}
        }
        assertThrows(IllegalArgumentException::class.java){Protocol.command(Protocol.Op.TAKE,0,s,key,challenge)}
        assertEquals(18,Protocol.command(Protocol.Op.RETURN,1,s,key,challenge).size)
        assertEquals(19,Protocol.command(Protocol.Op.SET_SPEED,2,s,key,challenge,speed=100).size)
    }
    @Test fun metadataRejectsReorderTimeoutAndInconsistentCounts() {
        fun part(index: Int,count: Int,data: String)=byteArrayOf(42,0,index.toByte(),count.toByte())+data.toByteArray()
        val a=part(0,2,"abcdefghijklmnop"); val b=part(1,2,"qrst")
        val read=Protocol.Reassembly()
        assertNull(read.receive(a,0)); assertArrayEquals("abcdefghijklmnopqrst".toByteArray(),read.receive(b,1))
        assertNull(read.receive(a,0)); assertNull(read.receive(b,3001))
        assertNull(read.receive(b,3002)); assertNull(read.receive(a,4000)); assertNull(read.receive(part(1,3,"qrst"),4001))
        assertNull(read.receive(part(0,2,"short"),5000))
    }
}
