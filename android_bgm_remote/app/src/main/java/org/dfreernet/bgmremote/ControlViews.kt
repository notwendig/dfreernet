package org.dfreernet.bgmremote

import android.content.Context
import android.graphics.*
import android.util.AttributeSet
import android.view.MotionEvent
import android.view.View
import kotlin.math.*

/** A held, single-pointer circular joystick. Every cancellation returns to neutral. */
class JoystickView(context: Context, attrs: AttributeSet? = null): View(context,attrs) {
    private val paint=Paint(Paint.ANTI_ALIAS_FLAG)
    private val gesture = JoystickGesture()
    val xValue get() = gesture.x
    val yValue get() = gesture.y
    private val radius get()=min(width,height)*0.40f
    fun neutral() {
        gesture.cancel()
        parent?.requestDisallowInterceptTouchEvent(false)
        invalidate()
    }
    override fun onTouchEvent(event: MotionEvent): Boolean {
        if (!isEnabled) { neutral(); return false }
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN -> {
                val accepted = gesture.start(
                    event.getPointerId(0), event.x - width / 2f, height / 2f - event.y, radius
                )
                parent?.requestDisallowInterceptTouchEvent(accepted)
            }
            MotionEvent.ACTION_MOVE -> if (event.pointerCount == 1) {
                gesture.move(event.getPointerId(0), event.x - width / 2f, height / 2f - event.y, radius)
            } else {
                neutral()
            }
            MotionEvent.ACTION_UP -> {
                neutral()
                performClick()
            }
            MotionEvent.ACTION_CANCEL, MotionEvent.ACTION_POINTER_DOWN, MotionEvent.ACTION_POINTER_UP -> neutral()
        }
        invalidate()
        return true
    }
    override fun performClick(): Boolean { super.performClick(); return true }
    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val cx=width/2f; val cy=height/2f; val r=radius
        paint.style=Paint.Style.FILL; paint.color=Color.rgb(231,238,248); canvas.drawCircle(cx,cy,r,paint)
        paint.style=Paint.Style.STROKE; paint.strokeWidth=3f; paint.color=Color.rgb(193,210,233)
        canvas.drawCircle(cx,cy,r,paint); canvas.drawCircle(cx,cy,r/2,paint)
        canvas.drawLine(cx-r,cy,cx+r,cy,paint); canvas.drawLine(cx,cy-r,cx,cy+r,paint)
        paint.style=Paint.Style.FILL; paint.color=if(isEnabled) Color.rgb(36,94,170) else Color.rgb(144,157,175)
        canvas.drawCircle(cx+xValue*r/100,cy-yValue*r/100,r*0.23f,paint)
        paint.style=Paint.Style.STROKE; paint.color=Color.WHITE; paint.strokeWidth=6f
        canvas.drawCircle(cx+xValue*r/100,cy-yValue*r/100,r*0.23f,paint)
    }
}

/** Selection illustration only. R-net does not report an actuator position here. */
class SeatView(context: Context, attrs: AttributeSet? = null): View(context,attrs) {
    private val paint=Paint(Paint.ANTI_ALIAS_FLAG)
    var axis=0; set(value) { if(field!=value) {field=value; invalidate()} }
    private val yellow=Color.rgb(241,215,33)
    private val grey=Color.rgb(155,169,185)
    override fun onDraw(canvas: Canvas) {
        super.onDraw(canvas)
        val scale=min(width/320f,height/240f)
        canvas.save(); canvas.translate((width-320*scale)/2,(height-240*scale)/2); canvas.scale(scale,scale)
        fun part(code: Int,l: Float,t: Float,r: Float,b: Float) {
            paint.style=Paint.Style.FILL; paint.color=if(axis==code)yellow else grey
            canvas.drawRoundRect(l,t,r,b,8f,8f,paint)
            paint.style=Paint.Style.STROKE; paint.color=Color.rgb(67,84,105); paint.strokeWidth=2f
            canvas.drawRoundRect(l,t,r,b,8f,8f,paint)
        }
        part(0x21,185f,24f,226f,132f) // backrest
        canvas.save(); canvas.rotate(if(axis==0x22)-8f else 0f,160f,145f)
        part(if(axis==0x22)0x22 else 0x20,106f,125f,224f,152f)
        part(0x20,156f,153f,176f,201f)
        canvas.restore()
        part(0x23,94f,155f,119f,193f); part(0x2d,99f,188f,114f,213f)
        part(0x2f,64f,210f,99f,226f); part(0x2e,103f,213f,138f,230f)
        paint.style=Paint.Style.FILL; paint.color=if(axis==0x20)yellow else grey
        canvas.drawRoundRect(143f,201f,209f,216f,7f,7f,paint)
        if(axis in 0x24..0x2c) { paint.color=yellow; paint.textSize=26f; paint.textAlign=Paint.Align.CENTER; canvas.drawText("%02X".format(axis),54f,100f,paint) }
        canvas.restore()
    }
}
