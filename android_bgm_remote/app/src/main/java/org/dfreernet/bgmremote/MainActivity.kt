package org.dfreernet.bgmremote

import android.Manifest
import android.annotation.SuppressLint
import android.app.Activity
import android.content.pm.PackageManager
import android.content.res.Configuration
import java.util.Locale
import android.os.*
import android.view.*
import android.widget.*

class MainActivity: Activity() {
    private lateinit var client: BleClient
    private lateinit var joystick: JoystickView
    private lateinit var seat: SeatView
    private val handler=Handler(Looper.getMainLooper())
    private val navigation=SeatNavigation()
    private var foreground=false
    private var heldY=0
    private var generation=-1L
    private var revision=-1
    private var seatCode=0
    private var addresses=listOf<String>()
    private var shownDevices=listOf<String>()
    private var closing=false
    private var closeDeadline=0L
    private var navigationError=false
    private fun now()=SystemClock.elapsedRealtime()
    private fun button(id: Int)=findViewById<Button>(id)
    private fun text(id: Int)=findViewById<TextView>(id)
    private fun visible(id: Int,show: Boolean) {findViewById<View>(id).visibility=if(show) View.VISIBLE else View.GONE}
    private fun movable(s: Protocol.Status?)=foreground && client.ready && s!=null && s.has(Protocol.ENABLED) && s.has(Protocol.OWNED) && s.has(Protocol.REMOTE) && s.has(Protocol.HELD) && !closing
    private fun neutral() { joystick.neutral(); heldY=0; navigation.cancel(); navigationError=false; client.updateAxes(0,0) }
    private fun act(op: Protocol.Op) { neutral(); client.action(op) }
    private val ticker=object:Runnable {
        override fun run() {
            val s=client.state
            navigation.tick(now())
            if(navigation.failed) {navigationError=true; heldY=0}
            val move=movable(s)
            client.updateAxes(if(move) {if(s?.mode==2)navigation.x else joystick.xValue} else 0,
                if(move) {if(s?.mode==2 && !navigation.busy)heldY else if(s?.mode==1)joystick.yValue else 0} else 0)
            if(closing && (s==null || (!s.has(Protocol.REMOTE)&&!s.has(Protocol.OWNED)) || now()>=closeDeadline)) {client.disconnect(); finish(); return}
            render(); handler.postDelayed(this,50)
        }
    }
    override fun onCreate(savedInstanceState: Bundle?) {
        if(BuildConfig.DEBUG) intent.getStringExtra("language")?.takeIf {it=="en" || it=="de"}?.let {language ->
            applyOverrideConfiguration(Configuration().apply {setLocale(Locale.forLanguageTag(language))})
        }
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)
        // Keep controls clear of system bars on Android 15's edge-to-edge window.
        val content=findViewById<View>(android.R.id.content)
        content.setOnApplyWindowInsetsListener { view,insets ->
            @Suppress("DEPRECATION") view.setPadding(insets.systemWindowInsetLeft,insets.systemWindowInsetTop,insets.systemWindowInsetRight,insets.systemWindowInsetBottom)
            insets
        }
        joystick=findViewById(R.id.joystick); seat=findViewById(R.id.seat)
        client=BleClient(this) {render()}
        findViewById<EditText>(R.id.key).setText(client.savedKey)
        button(R.id.scan).setOnClickListener {scanWithPermission()}
        button(R.id.connect).setOnClickListener {
            val index=findViewById<Spinner>(R.id.devices).selectedItemPosition
            addresses.getOrNull(index)?.let {client.connect(it,findViewById<EditText>(R.id.key).text.toString())}
        }
        button(R.id.disconnect).setOnClickListener {neutral(); client.disconnect()}
        button(R.id.take).setOnClickListener {act(if(client.state?.has(Protocol.REMOTE)==true) Protocol.Op.RETURN else Protocol.Op.TAKE)}
        button(R.id.mode).setOnClickListener {act(Protocol.Op.MODE)}
        button(R.id.speed).setOnClickListener {act(Protocol.Op.SPEED)}
        button(R.id.pause).setOnClickListener {act(if(client.state?.has(Protocol.SUSPENDED)==true) Protocol.Op.RESUME else Protocol.Op.PAUSE)}
        for((id,direction) in listOf(R.id.previous to -1,R.id.next to 1)) button(id).setOnClickListener {
            if(movable(client.state)) {neutral(); navigation.start(direction,client.state?.axis ?: 0,now()); render()}
        }
        hold(R.id.up,100); hold(R.id.down,-100)
        // Explicit local preview only. Demo never scans, connects or transmits.
        if(BuildConfig.DEBUG && intent.getBooleanExtra("demo",false)) client.demonstrate(if(intent.getBooleanExtra("seating",false))2 else 1)
        handler.post(ticker); render()
    }
    @SuppressLint("ClickableViewAccessibility")
    private fun hold(id: Int,y: Int) {
        button(id).setOnTouchListener {view,event ->
            when(event.actionMasked) {
                MotionEvent.ACTION_DOWN -> if(view.isEnabled && movable(client.state) && !navigation.busy) {heldY=y; view.isPressed=true; view.parent.requestDisallowInterceptTouchEvent(true)}
                MotionEvent.ACTION_MOVE -> if(event.pointerCount!=1 || event.x<0 || event.y<0 || event.x>view.width || event.y>view.height) {heldY=0; view.isPressed=false}
                MotionEvent.ACTION_UP,MotionEvent.ACTION_CANCEL,MotionEvent.ACTION_POINTER_DOWN -> {heldY=0; view.isPressed=false; view.parent.requestDisallowInterceptTouchEvent(false); if(event.actionMasked==MotionEvent.ACTION_UP)view.performClick()}
            }
            true
        }
    }
    private fun scanWithPermission() {
        val required=if(Build.VERSION.SDK_INT>=31) arrayOf(Manifest.permission.BLUETOOTH_SCAN,Manifest.permission.BLUETOOTH_CONNECT) else arrayOf(Manifest.permission.ACCESS_FINE_LOCATION)
        val missing=required.filter{checkSelfPermission(it)!=PackageManager.PERMISSION_GRANTED}
        if(missing.isEmpty())client.scan() else requestPermissions(missing.toTypedArray(),1)
    }
    override fun onRequestPermissionsResult(code: Int,permissions: Array<out String>,grants: IntArray) {
        super.onRequestPermissionsResult(code,permissions,grants)
        if(code==1 && grants.isNotEmpty() && grants.all{it==PackageManager.PERMISSION_GRANTED}) client.scan()
        else Toast.makeText(this,R.string.permissions_denied,Toast.LENGTH_LONG).show()
    }
    private fun axisName(code: Int): String = getString(when(code) {
        0x20->R.string.lift; 0x21->R.string.back; 0x22->R.string.tilt; 0x23->R.string.leg
        0x2d->R.string.leg_length; 0x2e->R.string.right_foot; 0x2f->R.string.left_foot
        else->if(code==0)R.string.axis_unknown else R.string.axis_number
    },code)
    @SuppressLint("MissingPermission")
    private fun render() {
        if(!::client.isInitialized) return
        val s=client.state
        if(s?.generation!=generation) {generation=s?.generation ?: -1; joystick.neutral(); heldY=0; navigation.cancel(); navigationError=false}
        if(s!=null && (s.revision!=revision || s.axis!=seatCode)) {revision=s.revision; seatCode=s.axis; navigation.confirm(s.axis,now())}
        val move=movable(s)
        if(!move) {joystick.neutral(); heldY=0; navigation.cancel()}
        findViewById<View>(android.R.id.content).keepScreenOn=foreground && client.ready && s?.has(Protocol.REMOTE)==true
        val seating=s?.mode==2
        visible(R.id.connection,!client.ready); visible(R.id.joystick,!seating); visible(R.id.seat,seating); visible(R.id.seating,seating); visible(R.id.seatHint,seating)
        text(R.id.status).text=if(closing)getString(R.string.pending_return) else if(navigationError)getString(R.string.navigation_failed) else listOf(client.message,client.names["status"].orEmpty(),client.names["detail"].orEmpty()).filter{it.isNotBlank()}.distinct().joinToString("\n")
        text(R.id.profile).text=client.names["profile"].orEmpty()
        text(R.id.axis).text=if(seating)client.names["axis"].orEmpty().ifBlank{axisName(s?.axis ?: 0)} else client.names["mode"].orEmpty()
        text(R.id.output).text=getString(R.string.output,s?.x ?: 0,s?.y ?: 0)
        seat.axis=s?.axis ?: 0; joystick.isEnabled=move && !seating
        button(R.id.take).setText(if(s?.has(Protocol.REMOTE)==true)R.string.return_control else R.string.take)
        button(R.id.take).isEnabled=client.ready && !closing && (s?.has(Protocol.REMOTE)==true || (s?.has(Protocol.ENABLED)==true && !s.has(Protocol.OWNED)))
        button(R.id.mode).text=client.names["mode"].orEmpty().ifBlank{getString(R.string.mode)}
        button(R.id.speed).text=getString(R.string.speed_value,s?.speed ?: 0)
        for(id in listOf(R.id.mode,R.id.speed))button(id).isEnabled=move
        for(id in listOf(R.id.previous,R.id.next))button(id).isEnabled=move && !navigation.busy
        for(id in listOf(R.id.up,R.id.down))button(id).isEnabled=move && !navigation.busy && s?.axis in 0x20..0x2f
        val paused=s?.has(Protocol.SUSPENDED)==true
        button(R.id.pause).setText(if(paused)R.string.resume else R.string.pause)
        button(R.id.pause).isEnabled=client.ready && !closing && (!paused || s?.has(Protocol.CAN_RESUME)==true)
        button(R.id.disconnect).isEnabled=client.ready || client.connecting || client.scanning
        button(R.id.scan).isEnabled=!client.scanning && !client.connecting
        button(R.id.connect).isEnabled=client.devices.isNotEmpty() && !client.connecting
        val names=client.devices.map{(address,device)->"${runCatching {device.name}.getOrNull() ?: "BGM"} · $address"}
        if(names!=shownDevices) {shownDevices=names; addresses=client.devices.keys.toList(); findViewById<Spinner>(R.id.devices).adapter=ArrayAdapter(this,android.R.layout.simple_spinner_dropdown_item,names)}
    }
    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus); if(!::client.isInitialized)return
        foreground=hasFocus; if(!hasFocus)neutral(); client.foreground(hasFocus); render()
    }
    override fun onPause() { if(::client.isInitialized) {foreground=false; neutral(); client.foreground(false)}; super.onPause() }
    @Deprecated("Supports Android 9+ with a confirmed-return grace period")
    override fun onBackPressed() {
        if(client.state?.has(Protocol.REMOTE)==true) {act(Protocol.Op.RETURN); closing=true; closeDeadline=now()+1000; render()}
        else {client.disconnect(); finish()}
    }
    override fun onDestroy() {handler.removeCallbacksAndMessages(null); if(::client.isInitialized)client.destroy(); super.onDestroy()}
}
