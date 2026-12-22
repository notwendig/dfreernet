package org.dfreernet.bgmremote

import android.annotation.SuppressLint
import android.bluetooth.*
import android.bluetooth.le.*
import android.content.*
import android.os.*
import org.json.JSONObject
import java.security.MessageDigest
import java.util.UUID
import kotlin.math.hypot
import kotlin.math.roundToInt

@Suppress("DEPRECATION")
@SuppressLint("MissingPermission") // Activity obtains the platform-specific runtime permissions first.
class BleClient(private val context: Context, private val changed: () -> Unit) {
    private val handler=Handler(Looper.getMainLooper())
    private val manager=context.getSystemService(BluetoothManager::class.java)
    private val adapter get()=manager?.adapter
    val devices=linkedMapOf<String,BluetoothDevice>()
    var state: Protocol.Status?=null; private set
    var names=mapOf<String,String>(); private set
    var message=context.getString(R.string.find_bgm); private set
    var scanning=false; private set
    var connecting=false; private set
    private var scanner: BluetoothLeScanner?=null
    private var scanCallback: ScanCallback?=null
    private var gatt: BluetoothGatt?=null
    private var bondReceiver: BroadcastReceiver?=null
    private var peer: BluetoothDevice?=null
    private var epoch=0L
    private var key=byteArrayOf()
    private var challenge=byteArrayOf()
    private var verified=false
    private var foreground=true
    private var destroyed=false
    private var demo=false
    private var sequence=0L
    private var lastStatus=0L
    private var lastUi=0L
    private var lastMetadata=-5000L
    private var x=0
    private var y=0
    private var busy: UUID?=null
    private var busySince=0L
    private var setupDeadline=0L
    private data class Pending(val op: Protocol.Op,val packet: ByteArray,val created: Long)
    private var pendingAction: Pending?=null
    private var proofRetries=0
    private var stage=0
    private val assembly=Protocol.Reassembly()
    val ready get()=demo || (verified && state?.has(Protocol.AUTHENTICATED)==true && now()-lastStatus<=250)
    val savedKey get()=BuildConfig.BGM_CONNECTION_KEY.ifEmpty {
        context.getSharedPreferences("ble",Context.MODE_PRIVATE).getString("key","").orEmpty()
    }
    private fun now()=SystemClock.elapsedRealtime()
    private fun msg(id: Int) { message=context.getString(id); changed() }
    private val ticker=object:Runnable { override fun run() { if (destroyed) return; tick(); handler.postDelayed(this,50) } }
    init { handler.post(ticker) }
    fun scan() {
        if (demo) return
        disconnect(); devices.clear()
        val radio=adapter
        if (radio==null || !radio.isEnabled) { msg(R.string.bluetooth_unavailable); return }
        scanner=radio.bluetoothLeScanner
        val attempt=epoch
        scanCallback=object:ScanCallback() {
            override fun onScanResult(type: Int,result: ScanResult) { handler.post { if (scanning && epoch==attempt) { devices[result.device.address]=result.device; changed() } } }
            override fun onScanFailed(error: Int) { handler.post { if (epoch==attempt) { stopScan(); msg(R.string.scan_failed) } } }
        }
        scanning=true; msg(R.string.searching)
        try {
            scanner?.startScan(listOf(ScanFilter.Builder().setServiceUuid(ParcelUuid(Protocol.SERVICE)).build()),
                ScanSettings.Builder().setScanMode(ScanSettings.SCAN_MODE_LOW_LATENCY).build(),scanCallback)
            handler.postDelayed({ if (epoch==attempt && scanning) { stopScan(); msg(if (devices.isEmpty()) R.string.no_bgm else R.string.select_bgm) } },10000)
        } catch (_:SecurityException) { stopScan(); msg(R.string.permissions_denied) }
    }
    private fun stopScan() { try { if (scanCallback!=null) scanner?.stopScan(scanCallback) } catch (_:SecurityException) { }; scanning=false; scanCallback=null }
    fun connect(address: String,secret: String) {
        val parsed=Protocol.key(secret)
        if (parsed==null) { msg(R.string.invalid_key); return }
        val device=devices[address] ?: return
        disconnect(); key=parsed; peer=device; connecting=true; setupDeadline=now()+60000
        context.getSharedPreferences("ble",Context.MODE_PRIVATE).edit().putString("key",secret.trim().lowercase()).apply()
        val attempt=epoch
        try {
            if (device.bondState==BluetoothDevice.BOND_BONDED) startGatt(device,attempt)
            else {
                bondReceiver=object:BroadcastReceiver() {
                    override fun onReceive(context: Context,intent: Intent) {
                        if (epoch!=attempt || device.bondState!=BluetoothDevice.BOND_BONDED) return
                        unregisterBond(); startGatt(device,attempt)
                    }
                }
                val filter=IntentFilter(BluetoothDevice.ACTION_BOND_STATE_CHANGED)
                if (Build.VERSION.SDK_INT>=33) context.registerReceiver(bondReceiver,filter,Context.RECEIVER_EXPORTED)
                else context.registerReceiver(bondReceiver,filter)
                msg(R.string.confirm_pairing)
                if (!device.createBond()) { disconnect(); msg(R.string.pairing_failed) }
            }
        } catch (_:SecurityException) { disconnect(); msg(R.string.permissions_denied) }
    }
    private fun unregisterBond() { bondReceiver?.let { try { context.unregisterReceiver(it) } catch (_:IllegalArgumentException) { } }; bondReceiver=null }
    private fun startGatt(device: BluetoothDevice,attempt: Long) {
        if (epoch!=attempt) return
        msg(R.string.connecting); setupDeadline=now()+60000
        gatt=device.connectGatt(context,false,object:BluetoothGattCallback() {
            private fun dispatch(connection: BluetoothGatt,block: ()->Unit) { handler.post { if (epoch==attempt && gatt===connection) try { block() } catch (_:SecurityException) { fail(R.string.permissions_denied) } } }
            override fun onConnectionStateChange(connection: BluetoothGatt,status: Int,newState: Int) = dispatch(connection) {
                if (status!=BluetoothGatt.GATT_SUCCESS || newState==BluetoothProfile.STATE_DISCONNECTED) { fail(R.string.disconnected); return@dispatch }
                if (newState==BluetoothProfile.STATE_CONNECTED) { msg(R.string.discovering); if (!connection.discoverServices()) fail(R.string.gatt_failed) }
            }
            override fun onServicesDiscovered(connection: BluetoothGatt,status: Int) = dispatch(connection) {
                val service=connection.getService(Protocol.SERVICE)
                if (status!=BluetoothGatt.GATT_SUCCESS || service==null || listOf(Protocol.CHALLENGE,Protocol.AUTH,Protocol.COMMAND,Protocol.STATUS,Protocol.NAMES).any { service.getCharacteristic(it)==null }) { fail(R.string.service_missing); return@dispatch }
                stage=1; subscribe(Protocol.STATUS)
            }
            override fun onDescriptorWrite(connection: BluetoothGatt,descriptor: BluetoothGattDescriptor,status: Int) = dispatch(connection) {
                busy=null
                if (status!=BluetoothGatt.GATT_SUCCESS) { fail(R.string.encrypted_pairing_required); return@dispatch }
                if (stage==1) { stage=2; subscribe(Protocol.NAMES) }
                else if (stage==2) { stage=3; read(Protocol.CHALLENGE) }
            }
            override fun onCharacteristicWrite(connection: BluetoothGatt,characteristic: BluetoothGattCharacteristic,status: Int) = dispatch(connection) {
                if (busy!=characteristic.uuid) return@dispatch
                busy=null
                if (status!=BluetoothGatt.GATT_SUCCESS) { fail(R.string.gatt_failed); return@dispatch }
                if (characteristic.uuid==Protocol.AUTH && stage==4) { stage=5; read(Protocol.AUTH) }
            }
            @Deprecated("Legacy callback for Android 9–12")
            override fun onCharacteristicRead(connection: BluetoothGatt,characteristic: BluetoothGattCharacteristic,status: Int) {
                if (Build.VERSION.SDK_INT<33) { val data=characteristic.value?.clone() ?: byteArrayOf(); dispatch(connection) { receivedRead(characteristic.uuid,data,status) } }
            }
            override fun onCharacteristicRead(connection: BluetoothGatt,characteristic: BluetoothGattCharacteristic,value: ByteArray,status: Int) = dispatch(connection) { receivedRead(characteristic.uuid,value.clone(),status) }
            @Deprecated("Legacy callback for Android 9–12")
            override fun onCharacteristicChanged(connection: BluetoothGatt,characteristic: BluetoothGattCharacteristic) {
                if (Build.VERSION.SDK_INT<33) { val data=characteristic.value?.clone() ?: byteArrayOf(); dispatch(connection) { receive(characteristic.uuid,data) } }
            }
            override fun onCharacteristicChanged(connection: BluetoothGatt,characteristic: BluetoothGattCharacteristic,value: ByteArray) = dispatch(connection) { receive(characteristic.uuid,value.clone()) }
        },BluetoothDevice.TRANSPORT_LE)
        if (gatt==null) fail(R.string.gatt_failed)
    }
    private fun characteristic(uuid: UUID)=gatt?.getService(Protocol.SERVICE)?.getCharacteristic(uuid)
    private fun subscribe(uuid: UUID) {
        val connection=gatt ?: return; val item=characteristic(uuid); val descriptor=item?.getDescriptor(Protocol.CCC)
        if (item==null || descriptor==null || !connection.setCharacteristicNotification(item,true)) { fail(R.string.notifications_missing); return }
        busy=uuid; busySince=now()
        val ok=if (Build.VERSION.SDK_INT>=33) connection.writeDescriptor(descriptor,BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE)==BluetoothStatusCodes.SUCCESS
        else { descriptor.value=BluetoothGattDescriptor.ENABLE_NOTIFICATION_VALUE; connection.writeDescriptor(descriptor) }
        if (!ok) fail(R.string.gatt_failed)
    }
    private fun read(uuid: UUID) { busy=uuid; busySince=now(); if (characteristic(uuid)?.let { gatt?.readCharacteristic(it) }!=true) fail(R.string.gatt_failed) }
    private fun write(uuid: UUID,data: ByteArray,type: Int): Boolean {
        val connection=gatt ?: return false; val item=characteristic(uuid) ?: return false
        val ok=if (Build.VERSION.SDK_INT>=33) connection.writeCharacteristic(item,data,type)==BluetoothStatusCodes.SUCCESS
        else { item.writeType=type; item.value=data; connection.writeCharacteristic(item) }
        if (ok) { busy=uuid; busySince=now() }
        return ok
    }
    private fun receivedRead(uuid: UUID,data: ByteArray,status: Int) { busy=null; if (status!=BluetoothGatt.GATT_SUCCESS) fail(R.string.gatt_failed) else receive(uuid,data) }
    private fun receive(uuid: UUID,data: ByteArray) {
        when (uuid) {
            Protocol.CHALLENGE -> { if (data.size!=16) { fail(R.string.protocol_error); return }; challenge=data; stage=4; msg(R.string.authenticating); if (!write(Protocol.AUTH,Protocol.clientProof(key,challenge),BluetoothGattCharacteristic.WRITE_TYPE_DEFAULT)) fail(R.string.gatt_failed) }
            Protocol.AUTH -> {
                if (!MessageDigest.isEqual(data,Protocol.serverProof(key,challenge))) {
                    if (proofRetries++<3) { val attempt=epoch; handler.postDelayed({if (epoch==attempt && gatt!=null && !verified) read(Protocol.AUTH)},100) }
                    else fail(R.string.authentication_failed)
                    return
                }
                verified=true; stage=6; read(Protocol.STATUS)
            }
            Protocol.STATUS -> {
                val current=Protocol.status(data) ?: run { fail(R.string.protocol_error); return }
                if (current.generation!=state?.generation) { x=0; y=0 }
                state=current; lastStatus=now()
                if (verified && current.has(Protocol.AUTHENTICATED)) { if(!foreground) {fail(R.string.inactive); return}; connecting=false; message=context.getString(R.string.authenticated) }
                changed()
            }
            Protocol.NAMES -> if (verified) {
                val complete=assembly.receive(data,now()) ?: return
                try {
                    val objectData=JSONObject(String(complete,Charsets.UTF_8)); val fields=listOf("profile","mode","axis","status","detail")
                    if (fields.any { objectData.get(it) !is String || objectData.getString(it).length>300 }) { fail(R.string.protocol_error); return }
                    names=fields.associateWith { objectData.getString(it) }; changed()
                } catch (_:Exception) { fail(R.string.protocol_error) }
            }
        }
    }
    fun updateAxes(inputX: Int,inputY: Int) {
        val length=hypot(inputX.toDouble(),inputY.toDouble()); val scale=if (length>100) 100/length else 1.0
        val previous=x
        x=(inputX*scale).roundToInt().coerceIn(-100,100); y=(inputY*scale).roundToInt().coerceIn(-100,100); lastUi=now()
        if (demo && (state?.x!=x || state?.y!=y)) {
            state=state?.let { s ->
                val select=s.mode==2 && kotlin.math.abs(x)>50 && kotlin.math.abs(previous)<=50
                s.copy(x=x,y=y,axis=if(select)0x20+(s.axis-0x20+if(x>0)1 else 15)%16 else s.axis,revision=if(select)(s.revision+1)%256 else s.revision)
            }
            if(state?.mode==2) names=names+("axis" to "Demo %02X".format(state?.axis))
            changed()
        }
    }
    fun action(op: Protocol.Op,speed: Int=0) {
        if (!ready || !foreground) return
        if (demo) { demoAction(op,speed); return }
        if (sequence>=0xffffffffL) { fail(R.string.reconnect_required); return }
        val current=state ?: return
        val stopping=listOf(Protocol.Op.RETURN,Protocol.Op.PAUSE)
        if (pendingAction?.op in stopping && op !in stopping) return
        pendingAction=Pending(op,Protocol.command(op,++sequence,current,key,challenge,speed=speed),now())
        flushAction()
    }
    private fun flushAction() {
        val pending=pendingAction ?: return
        if (now()-pending.created>150) { pendingAction=null; if (pending.op==Protocol.Op.RETURN || pending.op==Protocol.Op.PAUSE) fail(R.string.disconnected); return }
        if (busy!=null) return
        pendingAction=null
        if (!write(Protocol.COMMAND,pending.packet,BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE)) fail(R.string.gatt_failed)
    }
    private fun tick() {
        if (demo) return
        if (connecting && now()>setupDeadline) { fail(R.string.connection_timeout); return }
        if (state!=null && now()-lastStatus>250) { fail(R.string.status_timeout); return }
        if (busy!=null && now()-busySince>if (verified) 250 else 60000) { fail(R.string.gatt_failed); return }
        if (!ready || !foreground) return
        flushAction()
        if (names.isEmpty() && busy==null && pendingAction==null && now()-lastMetadata>4000) { lastMetadata=now(); action(Protocol.Op.METADATA) }
        val current=state ?: return
        if (!current.has(Protocol.REMOTE)) return
        if (now()-lastUi>150) { fail(R.string.input_timeout); return }
        if (busy!=null) return // Never queue old axes behind a slow GATT operation.
        val move=current.has(Protocol.OWNED) && current.has(Protocol.ENABLED) && current.has(Protocol.HELD)
        if (sequence>=0xffffffffL) { fail(R.string.reconnect_required); return }
        val packet=Protocol.command(Protocol.Op.AXES,++sequence,current,key,challenge,if (move) x else 0,if (move) y else 0)
        if (!write(Protocol.COMMAND,packet,BluetoothGattCharacteristic.WRITE_TYPE_NO_RESPONSE)) fail(R.string.gatt_failed)
    }
    fun foreground(active: Boolean) { foreground=active; if (!active && !demo && !connecting) { disconnect(); msg(R.string.inactive) } }
    fun disconnect() {
        epoch++; demo=false; stopScan(); unregisterBond(); connecting=false; message=context.getString(R.string.disconnected)
        val old=gatt; gatt=null; try { old?.disconnect(); old?.close() } catch (_:SecurityException) { }
        verified=false; state=null; names=emptyMap(); assembly.reset(); sequence=0; busy=null; pendingAction=null; proofRetries=0; stage=0; x=0; y=0
        if (!destroyed) changed()
    }
    private fun fail(reason: Int) { disconnect(); msg(reason) }
    fun destroy() { destroyed=true; handler.removeCallbacks(ticker); disconnect() }
    fun demonstrate(mode: Int=1) { demo=true; verified=true; state=Protocol.Status(255 and Protocol.SUSPENDED.inv(),mode,20,0,0,0x20,1,0,1,0); names=mapOf("profile" to "Demo Attendant","mode" to if (mode==1) "Demo Drive" else "Demo Seating","axis" to "Demo Lift","status" to context.getString(R.string.offline_demo),"detail" to ""); message=context.getString(R.string.offline_demo); changed() }
    private fun demoAction(op: Protocol.Op,speed: Int) {
        val s=state ?: return
        state=when (op) {
            Protocol.Op.TAKE -> s.copy(flags=s.flags or Protocol.OWNED or Protocol.REMOTE or Protocol.HELD)
            Protocol.Op.RETURN -> s.copy(flags=s.flags and (Protocol.OWNED or Protocol.REMOTE or Protocol.HELD).inv())
            Protocol.Op.MODE -> s.copy(mode=if (s.mode==1) 2 else 1)
            Protocol.Op.SPEED -> s.copy(speed=if (s.speed>=100) 0 else s.speed+20)
            Protocol.Op.SET_SPEED -> s.copy(speed=speed.coerceIn(0,100))
            Protocol.Op.PAUSE -> s.copy(flags=(s.flags or Protocol.SUSPENDED or Protocol.CAN_RESUME) and (Protocol.OWNED or Protocol.REMOTE or Protocol.HELD or Protocol.ENABLED).inv())
            Protocol.Op.RESUME -> s.copy(flags=(s.flags or Protocol.ENABLED) and Protocol.SUSPENDED.inv())
            else -> s
        }.copy(x=0,y=0,generation=s.generation+1)
        names=names+("mode" to if(state?.mode==1)"Demo Drive" else "Demo Seating")
        changed()
    }
}
