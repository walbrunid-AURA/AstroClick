package com.astroclicker.app

import android.accessibilityservice.AccessibilityService
import android.accessibilityservice.GestureDescription
import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.content.Intent
import android.graphics.Color
import android.graphics.Path
import android.graphics.PixelFormat
import android.graphics.drawable.GradientDrawable
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.os.SystemClock
import android.view.Gravity
import android.view.MotionEvent
import android.view.View
import android.view.WindowManager
import android.view.accessibility.AccessibilityEvent
import android.widget.LinearLayout
import android.widget.TextView
import android.widget.Toast
import java.util.Calendar
import kotlin.random.Random

/**
 * Serviço de acessibilidade que faz os toques.
 * Mostra um painel flutuante mínimo (mover, iniciar/parar, adicionar ponto, fechar)
 * e o alvo (círculo azul). Todas as opções ficam na tela principal do app (ClickConfig).
 */
class ClickService : AccessibilityService() {

    companion object {
        @Volatile
        var instance: ClickService? = null
        private const val CHANNEL = "astroclicker"
        private const val NOTIF_ID = 1
    }

    private lateinit var wm: WindowManager
    private val handler = Handler(Looper.getMainLooper())

    private var panel: View? = null
    private var marker: View? = null
    private var markerLp: WindowManager.LayoutParams? = null
    private var btnPlay: TextView? = null
    private var lblInfo: TextView? = null

    var running = false
        private set
    var clicks = 0
        private set

    /** 0 = parado, 1 = aguardando para começar, 2 = clicando. */
    var phase = 0
        private set

    private var waitUntil = 0L
    private var startTime = 0L
    private var seqIdx = 0
    private var lastNotif = 0L

    private fun dp(v: Int): Int = (v * resources.displayMetrics.density).toInt()

    private fun pointPath(pt: FloatArray): Path {
        val path = Path()
        path.moveTo(pt[0], pt[1])
        return path
    }

    private fun markerPoint(): FloatArray? {
        val m = marker ?: return null
        val loc = IntArray(2)
        m.getLocationOnScreen(loc)
        return floatArrayOf(loc[0] + m.width / 2f, loc[1] + m.height / 2f)
    }

    private fun targetPoint(): FloatArray? {
        if (ClickConfig.manual) {
            return floatArrayOf(ClickConfig.manualX.toFloat(), ClickConfig.manualY.toFloat())
        }
        return markerPoint()
    }

    fun waitLeftSec(): Long {
        val left = waitUntil - SystemClock.elapsedRealtime()
        return if (left <= 0L) 0L else (left + 999L) / 1000L
    }

    fun cps(): Double {
        if (!running || phase != 2) return 0.0
        val el = SystemClock.elapsedRealtime() - startTime
        return if (el > 0L) clicks * 1000.0 / el else 0.0
    }

    private val begin = Runnable {
        if (running) {
            phase = 2
            startTime = SystemClock.elapsedRealtime()
            seqIdx = 0
            tickNow()
        }
    }

    private val tick = Runnable { tickNow() }

    private val waitTick = object : Runnable {
        override fun run() {
            if (running && phase == 1) {
                updateInfo()
                handler.postDelayed(this, 1000L)
            }
        }
    }

    private fun tickNow() {
        if (!running) return

        if (ClickConfig.stopMin > 0L &&
            SystemClock.elapsedRealtime() - startTime >= ClickConfig.stopMin * 60000L
        ) {
            stopClicking()
            return
        }

        val useSeq = ClickConfig.seqUse && ClickConfig.seq.isNotEmpty()
        var baseWait = ClickConfig.intervalMs
        val pt: FloatArray?
        if (useSeq) {
            val p = ClickConfig.seq[seqIdx % ClickConfig.seq.size]
            seqIdx = (seqIdx + 1) % ClickConfig.seq.size
            pt = floatArrayOf(p[0].toFloat(), p[1].toFloat())
            baseWait = p[2].toLong()
        } else {
            pt = targetPoint()
        }
        if (pt == null) {
            stopClicking()
            return
        }

        var gap = 30L
        val b = GestureDescription.Builder()
        when (ClickConfig.clickType) {
            1 -> {
                b.addStroke(GestureDescription.StrokeDescription(pointPath(pt), 0L, 20L))
                b.addStroke(GestureDescription.StrokeDescription(pointPath(pt), 90L, 20L))
                gap = 140L
            }
            2 -> {
                b.addStroke(GestureDescription.StrokeDescription(pointPath(pt), 0L, 600L))
                gap = 650L
            }
            else -> {
                b.addStroke(GestureDescription.StrokeDescription(pointPath(pt), 0L, 20L))
            }
        }
        dispatchGesture(b.build(), null, null)

        clicks++
        updateInfo()
        if (ClickConfig.repeat > 0 && clicks >= ClickConfig.repeat) {
            stopClicking()
            return
        }

        var wait = baseWait
        val j = ClickConfig.jitterMs
        if (j > 0L) wait += Random.nextLong(-j, j + 1L)
        if (wait < gap) wait = gap
        if (ClickConfig.stopMin > 0L) {
            val left = ClickConfig.stopMin * 60000L - (SystemClock.elapsedRealtime() - startTime)
            if (left > 0L && left < wait) wait = left
        }
        handler.postDelayed(tick, wait)
    }

    override fun onServiceConnected() {
        super.onServiceConnected()
        instance = this
        wm = getSystemService(WINDOW_SERVICE) as WindowManager
        ClickConfig.load(this)
    }

    override fun onAccessibilityEvent(event: AccessibilityEvent?) {}

    override fun onInterrupt() {
        stopClicking()
    }

    override fun onUnbind(intent: Intent?): Boolean {
        hidePanel()
        instance = null
        return super.onUnbind(intent)
    }

    override fun onDestroy() {
        hidePanel()
        instance = null
        super.onDestroy()
    }

    fun isPanelVisible(): Boolean = panel != null

    /** Mostra o painel flutuante e o alvo. */
    fun showPanel() {
        if (panel != null) return

        // ---- alvo (onde o toque acontece)
        val size = dp(48)
        val target = View(this)
        val ring = GradientDrawable()
        ring.shape = GradientDrawable.OVAL
        ring.setColor(Color.parseColor("#554F8CFF"))
        ring.setStroke(dp(3), Color.parseColor("#4F8CFF"))
        target.background = ring

        val mLp = WindowManager.LayoutParams(
            size, size,
            WindowManager.LayoutParams.TYPE_ACCESSIBILITY_OVERLAY,
            WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE or
                WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN or
                WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS,
            PixelFormat.TRANSLUCENT
        )
        mLp.gravity = Gravity.TOP or Gravity.START
        mLp.x = resources.displayMetrics.widthPixels / 2 - size / 2
        mLp.y = resources.displayMetrics.heightPixels / 2 - size / 2
        attachDrag(target, mLp, target)

        // ---- painel flutuante mínimo
        val bar = LinearLayout(this)
        bar.orientation = LinearLayout.HORIZONTAL
        bar.gravity = Gravity.CENTER_VERTICAL
        val bg = GradientDrawable()
        bg.cornerRadius = dp(28).toFloat()
        bg.setColor(Color.parseColor("#EE1E1F26"))
        bar.background = bg
        bar.setPadding(dp(8), dp(4), dp(8), dp(4))

        val handle = makeText("⠿", 22)
        val play = makeText("▶", 22)
        val add = makeText("+", 22)
        val info = makeText("", 13)
        info.minWidth = dp(96)
        info.gravity = Gravity.CENTER
        val close = makeText("✕", 18)

        bar.addView(handle)
        bar.addView(play)
        bar.addView(add)
        bar.addView(info)
        bar.addView(close)

        val pLp = WindowManager.LayoutParams(
            WindowManager.LayoutParams.WRAP_CONTENT,
            WindowManager.LayoutParams.WRAP_CONTENT,
            WindowManager.LayoutParams.TYPE_ACCESSIBILITY_OVERLAY,
            WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE or
                WindowManager.LayoutParams.FLAG_LAYOUT_IN_SCREEN or
                WindowManager.LayoutParams.FLAG_LAYOUT_NO_LIMITS,
            PixelFormat.TRANSLUCENT
        )
        pLp.gravity = Gravity.TOP or Gravity.START
        pLp.x = dp(16)
        pLp.y = dp(120)
        attachDrag(handle, pLp, bar)

        play.setOnClickListener {
            if (running) stopClicking() else startClicking()
        }
        add.setOnClickListener { addPointFromMarker() }
        close.setOnClickListener { hidePanel() }

        marker = target
        markerLp = mLp
        panel = bar
        btnPlay = play
        lblInfo = info

        wm.addView(target, mLp)
        wm.addView(bar, pLp)
        updateInfo()
    }

    fun hidePanel() {
        stopClicking()
        val p = panel
        val m = marker
        if (p != null) {
            try { wm.removeView(p) } catch (e: Exception) {}
        }
        if (m != null) {
            try { wm.removeView(m) } catch (e: Exception) {}
        }
        panel = null
        marker = null
        markerLp = null
        btnPlay = null
        lblInfo = null
    }

    /** Guarda a posição atual do círculo azul como mais um ponto da sequência. */
    private fun addPointFromMarker() {
        val pt = markerPoint() ?: return
        if (ClickConfig.seq.size >= ClickConfig.MAX_SEQ) return
        val delay = if (ClickConfig.intervalMs > 3600000L) 3600000L else ClickConfig.intervalMs
        ClickConfig.seq.add(intArrayOf(pt[0].toInt(), pt[1].toInt(), delay.toInt()))
        ClickConfig.save(this)
        val n = ClickConfig.seq.size
        Toast.makeText(this, tr("Ponto $n adicionado", "Point $n added"), Toast.LENGTH_SHORT).show()
    }

    /** Começa a clicar, usando as opções de ClickConfig (com o atraso inicial ou o horário agendado). */
    fun startClicking() {
        if (running) return
        if (panel == null) showPanel()
        running = true
        clicks = 0
        phase = 1
        btnPlay?.text = "⏸"
        setMarkerTouchable(false)

        var d = ClickConfig.delayMs
        if (ClickConfig.schedUse) {
            val c = Calendar.getInstance()
            val nowS = c.get(Calendar.HOUR_OF_DAY) * 3600 + c.get(Calendar.MINUTE) * 60 + c.get(Calendar.SECOND)
            var diff = ClickConfig.schedH * 3600 + ClickConfig.schedM * 60 - nowS
            if (diff <= 0) diff += 86400
            d = diff * 1000L
        }
        waitUntil = SystemClock.elapsedRealtime() + d
        lastNotif = 0L
        handler.postDelayed(begin, d)
        handler.postDelayed(waitTick, 1000L)
        updateInfo()
    }

    fun stopClicking() {
        if (!running) return
        val wasClicking = phase == 2
        running = false
        phase = 0
        handler.removeCallbacks(begin)
        handler.removeCallbacks(waitTick)
        handler.removeCallbacks(tick)
        btnPlay?.text = "▶"
        setMarkerTouchable(true)

        if (wasClicking && clicks > 0) {
            val secs = (SystemClock.elapsedRealtime() - startTime) / 1000L
            val c = if (secs > 0L) clicks.toDouble() / secs else clicks.toDouble()
            val line = tr(
                "$clicks cliques em $secs s (" + String.format("%.1f", c) + "/s)",
                "$clicks clicks in $secs s (" + String.format("%.1f", c) + "/s)"
            )
            ClickConfig.pushHistory(this, line)
        }
        cancelNotification()
        updateInfo()
    }

    private fun setMarkerTouchable(touchable: Boolean) {
        val m = marker ?: return
        val lp = markerLp ?: return
        if (touchable) {
            lp.flags = lp.flags and WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE.inv()
            m.alpha = 1f
        } else {
            // deixa o toque passar pelo alvo
            lp.flags = lp.flags or WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE
            m.alpha = 0.35f
        }
        try { wm.updateViewLayout(m, lp) } catch (e: Exception) {}
    }

    private fun makeText(t: String, sp: Int): TextView {
        val v = TextView(this)
        v.text = t
        v.setTextColor(Color.WHITE)
        v.textSize = sp.toFloat()
        v.gravity = Gravity.CENTER
        v.setPadding(dp(10), dp(6), dp(10), dp(6))
        return v
    }

    /** Arrasta [window] (com seus LayoutParams) ao mexer em [grip]. */
    private fun attachDrag(grip: View, lp: WindowManager.LayoutParams, window: View) {
        var startX = 0f
        var startY = 0f
        var origX = 0
        var origY = 0
        grip.setOnTouchListener { _, e ->
            when (e.action) {
                MotionEvent.ACTION_DOWN -> {
                    startX = e.rawX
                    startY = e.rawY
                    origX = lp.x
                    origY = lp.y
                    true
                }
                MotionEvent.ACTION_MOVE -> {
                    lp.x = origX + (e.rawX - startX).toInt()
                    lp.y = origY + (e.rawY - startY).toInt()
                    try { wm.updateViewLayout(window, lp) } catch (e2: Exception) {}
                    true
                }
                else -> true
            }
        }
    }

    private fun updateInfo() {
        lblInfo?.text = when {
            running && phase == 1 -> tr("Aguardando ${waitLeftSec()} s", "Waiting ${waitLeftSec()} s")
            running -> tr("Cliques: $clicks", "Clicks: $clicks")
            else -> tr("Parado · $clicks", "Stopped · $clicks")
        }
        if (running) maybeNotify()
    }

    // ---------------------------------------------------------- notificação
    private fun maybeNotify() {
        val now = SystemClock.elapsedRealtime()
        if (now - lastNotif < 1000L) return
        lastNotif = now
        try {
            val nm = getSystemService(NOTIFICATION_SERVICE) as NotificationManager
            if (Build.VERSION.SDK_INT >= 26) {
                nm.createNotificationChannel(
                    NotificationChannel(CHANNEL, "AstroClicker", NotificationManager.IMPORTANCE_LOW)
                )
            }
            val b = if (Build.VERSION.SDK_INT >= 26) {
                Notification.Builder(this, CHANNEL)
            } else {
                Notification.Builder(this)
            }
            val open = PendingIntent.getActivity(
                this, 0, Intent(this, MainActivity::class.java), PendingIntent.FLAG_IMMUTABLE
            )
            b.setSmallIcon(R.drawable.ic_launcher)
            b.setContentTitle("AstroClicker")
            b.setContentText(
                if (phase == 1) tr("Aguardando ${waitLeftSec()} s para começar", "Starting in ${waitLeftSec()} s")
                else tr("Clicando... $clicks cliques", "Clicking... $clicks clicks")
            )
            b.setOngoing(true)
            b.setOnlyAlertOnce(true)
            b.setContentIntent(open)
            nm.notify(NOTIF_ID, b.build())
        } catch (e: Exception) {
            // sem permissão de notificação: segue sem avisar
        }
    }

    private fun cancelNotification() {
        try {
            val nm = getSystemService(NOTIFICATION_SERVICE) as NotificationManager
            nm.cancel(NOTIF_ID)
        } catch (e: Exception) {
        }
    }
}
