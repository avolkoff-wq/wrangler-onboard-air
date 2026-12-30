package air.wrangler

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.graphics.RectF
import android.graphics.Typeface
import android.view.HapticFeedbackConstants
import android.view.MotionEvent
import android.view.View
import kotlin.math.abs
import kotlin.math.max
import kotlin.math.min

/** One DinMeter menu level (firmware ui_screens.h menuBlob). */
class MenuList(val group: Int, val cursor: Int, val title: String, val rows: List<Row>) {
    /** kind: 0 action, 1 group, 2 back, 3 exit, 4 switch on, 5 switch off, 6 waiting for the second press */
    class Row(val kind: Int, val label: String, val value: String)

    companion object {
        fun decode(b: ByteArray): MenuList? {
            if (b.size < 6 || b[0] != 'M'.code.toByte() || b[1].toInt() != 1) return null
            var p = 2
            fun u8() = b[p++].toInt() and 0xFF
            fun str(): String { val l = u8(); val s = String(b, p, min(l, b.size - p), Charsets.ISO_8859_1); p += l; return s }
            val g = u8(); val cur = u8(); val n = u8(); val title = str()
            val rows = ArrayList<Row>(n)
            repeat(n) { if (p < b.size) rows.add(Row(u8(), str(), str())) }
            return MenuList(if (g == 255) -1 else g, cur, title, rows)
        }

        /** "CALIBRATE GAUGE" -> "Calibrate gauge", keeping AUX3, Wi-Fi and the like */
        fun nice(s: String): String {
            if (s.isEmpty() || s.any { it.isLowerCase() } || s.any { it.isDigit() }) return s   // 285/70R17, 0.80 stay as they are
            val words = s.lowercase().split(" ").map { w ->
                when (w) { "aux3" -> "AUX3"; "aux4" -> "AUX4"; "wifi" -> "Wi-Fi"; "bluetooth" -> "Bluetooth"; "demo" -> "Demo"; else -> w }
            }.joinToString(" ")
            return words.replaceFirstChar { it.uppercase() }
        }
    }
}

/**
 * The DinMeter menu as a carousel (DinMeter 0.9.0, owner: "like the stock M5 menu"): the entry under the DinMeter cursor
 * is a big card with its picture, name and value, the next ones wait small below and glide up when the knob turns.
 * The DinMeter keeps the cursor and does the work: a tap on a small card turns its knob there, a tap on the big card
 * presses, a swipe turns, the back arrow sends the back key, Done leaves the menu.
 */
class MenuView(ctx: Context, private val send: (Int) -> Unit) : View(ctx) {
    var menu: MenuList? = null
        set(v) {
            if (field?.group != v?.group) tween.clear()
            field = v
            invalidate()
        }

    private val dp = resources.displayMetrics.density
    private val p = Paint(Paint.ANTI_ALIAS_FLAG)
    private val bold = Typeface.create(Typeface.create("sans-serif-condensed", Typeface.BOLD), 800, false)
    private val r = RectF()
    private val BLUE = 0xFFFFB020.toInt();   /* the accent: amber */ private val CARD = 0xFF1C1C1E.toInt()
    private val GREY = 0xFF8E8E93.toInt(); private val GREEN = 0xFF30D158.toInt(); private val RED = 0xFFFF453A.toInt()

    private val navH get() = 44 * dp
    private val titleH get() = 52 * dp
    private val side get() = 16 * dp
    private val tween = CardTween()
    private val shown = ArrayList<Pair<Int, RectF>>()   // k (0 big, 1.. small) and its box, for taps
    private val rc = RectF()

    private fun listTop() = navH + titleH + 8 * dp
    private fun presetOf(label: String) = HomeView.PRESETS.indexOfFirst { it.uppercase() == label }

    override fun onDraw(c: Canvas) {
        c.drawColor(Color.BLACK)
        val m = menu ?: return
        val w = width.toFloat(); val h = height.toFloat()
        val now = android.os.SystemClock.uptimeMillis()
        // nav bar: back on the left inside a group, Done on the right
        p.typeface = bold; p.textSize = 17 * dp; p.color = BLUE; p.letterSpacing = 0.08f
        if (m.group >= 0) {
            p.textSize = 30 * dp; c.drawText("‹", side - 4 * dp, navH * 0.78f, p)
            p.textSize = 17 * dp; c.drawText("MENU", side + 14 * dp, navH * 0.66f, p)
        }
        p.textSize = 17 * dp; c.drawText("DONE", w - side - p.measureText("DONE"), navH * 0.66f, p)
        // large title
        p.textSize = 28 * dp; p.color = Color.WHITE
        c.drawText(if (m.group < 0) "SETTINGS" else m.title.uppercase(), side, navH + titleH * 0.75f, p)
        p.letterSpacing = 0f

        val rows = m.rows; val n = rows.size
        if (n == 0) return
        val cur = m.cursor.coerceIn(0, n - 1)
        val cw = w - 2 * side; val gap = 10 * dp
        val bigH = min(cw * 0.5f, (h - listTop()) * 0.42f)
        val mh = bigH * 0.56f; val mw = (cw - 2 * gap) / 2.45f
        val top = listTop()
        fun slot(k: Int): RectF = when {
            k == 0 -> RectF(side, top, side + cw, top + bigH)
            k == n - 1 && n > 2 -> RectF(w + gap, top, w + gap + mw, top + mh)
            else -> { val x = side + (k - 1) * (mw + gap); RectF(x, top + bigH + 12 * dp, x + mw, top + bigH + 12 * dp + mh) }
        }
        val base = (m.group + 2) * 100
        tween.begin()
        for (i in 0 until n) tween.set(base + i, slot(((i - cur) % n + n) % n), CardTween.SPRING, now)
        tween.end()
        shown.clear()
        for (k in n - 1 downTo 0) {
            val i = (cur + k) % n; val row = rows[i]
            val at = tween.at(base + i, now, rc) ?: continue
            if (at.left > w || at.right < 0) continue
            val big = at.width() > (mw + cw) / 2
            val rad = (if (big) 24f else 16f) * dp
            p.color = CARD; c.drawRoundRect(at, rad, rad, p)
            val label = if (row.kind == 2) "BACK" else row.label.uppercase()
            val atRest = kotlin.math.abs(tween.scale(base + i, now) - 1f) < 0.05f
            val pi = presetOf(label)
            if (big) {
                // picture on the left: a preset scene or the entry's drawing
                val q = at.height() * 0.62f
                if (pi >= 0) {
                    val sw = q / 0.62f
                    c.save(); r.set(at.left + 14 * dp, at.centerY() - q / 2, at.left + 14 * dp + sw, at.centerY() + q / 2)
                    c.clipRect(r); c.translate(r.left, r.top); SceneArt.draw(c, pi, sw, q); c.restore()
                } else MenuIcons.draw(c, label, at.left + 18 * dp, at.centerY() - q / 2, q, CARD)
                if (atRest) {
                    val tx = at.right - 18 * dp
                    val maxW = at.width() - (if (pi >= 0) q / 0.62f else q) - 48 * dp
                    val text = if (row.kind == 6) "PRESS AGAIN" else label
                    p.typeface = bold; p.letterSpacing = 0.06f; p.color = if (row.kind == 6) RED else Color.WHITE
                    var size = min(30 * dp, at.height() * 0.22f); p.textSize = size
                    var lines = listOf(text)
                    if (p.measureText(text) > maxW) {   // two lines, split at the space that balances them
                        val words = text.split(" ")
                        lines = (1 until words.size).map { listOf(words.take(it).joinToString(" "), words.drop(it).joinToString(" ")) }
                            .minByOrNull { l -> l.maxOf { p.measureText(it) } } ?: lines
                        while (lines.maxOf { p.measureText(it) } > maxW && size > 14 * dp) { size -= 1 * dp; p.textSize = size }
                    }
                    var y = at.top + 18 * dp + size
                    for (l in lines) { c.drawText(l, tx - p.measureText(l), y, p); y += size * 1.1f }
                    val vy = at.bottom - 18 * dp
                    when (row.kind) {
                        4, 5 -> toggle(c, tx, vy - 10 * dp, row.kind == 4)
                        1 -> { p.color = 0xFF5A5A5E.toInt(); p.textSize = 34 * dp; c.drawText("›", tx - p.measureText("›"), vy + 4 * dp, p) }
                        else -> if (row.value.isNotEmpty()) {
                            p.color = GREY; p.textSize = 20 * dp; val v = row.value.uppercase()
                            c.drawText(v, tx - p.measureText(v), vy, p)
                        }
                    }
                    p.letterSpacing = 0f
                }
            } else {
                val labelH = 24 * dp
                val q = min(at.height() - labelH - 8 * dp, at.width() * 0.7f)
                if (pi >= 0) {
                    val sw = min(at.width() - 12 * dp, q / 0.62f); val sh = sw * 0.62f
                    c.save(); r.set(at.centerX() - sw / 2, at.top + 6 * dp, at.centerX() + sw / 2, at.top + 6 * dp + sh)
                    c.clipRect(r); c.translate(r.left, r.top); SceneArt.draw(c, pi, sw, sh); c.restore()
                } else MenuIcons.draw(c, label, at.centerX() - q / 2, at.top + 6 * dp, q, CARD)
                if (atRest) {
                    p.typeface = bold; p.textSize = 14 * dp; p.letterSpacing = 0.06f; p.color = 0xFFC7C7CC.toInt()
                    val t = MenuIcons.short(label); c.drawText(t, at.centerX() - p.measureText(t) / 2, at.bottom - 8 * dp, p); p.letterSpacing = 0f
                }
            }
            p.style = Paint.Style.STROKE; p.strokeWidth = 1 * dp; p.color = 0x1AFFFFFF; c.drawRoundRect(at, rad, rad, p); p.style = Paint.Style.FILL
            shown.add(k to RectF(at))
        }
        // where in the menu
        p.typeface = bold; p.textSize = 17 * dp; p.color = GREY; p.letterSpacing = 0.1f
        val pos = "${cur + 1} / $n"
        c.drawText(pos, w / 2 - p.measureText(pos) / 2, top + bigH + 12 * dp + mh + 34 * dp, p); p.letterSpacing = 0f
        if (tween.busy(now)) postInvalidateOnAnimation()
    }

    private fun toggle(c: Canvas, right: Float, cy: Float, on: Boolean) {
        val tw = 51 * dp; val th = 31 * dp
        r.set(right - tw, cy - th / 2, right, cy + th / 2)
        p.color = if (on) GREEN else 0xFF39393D.toInt(); c.drawRoundRect(r, th / 2, th / 2, p)
        p.color = Color.WHITE
        c.drawCircle(if (on) right - th / 2 else right - tw + th / 2, cy, th / 2 - 2 * dp, p)
    }

    // ---------- touch: a tap on a card, a swipe turns, the nav buttons ----------
    private var downX = 0f; private var stepped = 0; private var swiping = false
    override fun onTouchEvent(e: MotionEvent): Boolean {
        when (e.actionMasked) {
            MotionEvent.ACTION_DOWN -> { downX = e.x; stepped = 0; swiping = false; return true }
            MotionEvent.ACTION_MOVE -> {
                val want = ((downX - e.x) / (70 * dp)).toInt()
                if (want != 0) { swiping = true; parent.requestDisallowInterceptTouchEvent(true) }
                while (stepped < want) { send(Ble.RIGHT); stepped++; performHapticFeedback(HapticFeedbackConstants.CLOCK_TICK) }
                while (stepped > want) { send(Ble.LEFT); stepped--; performHapticFeedback(HapticFeedbackConstants.CLOCK_TICK) }
            }
            MotionEvent.ACTION_UP -> if (!swiping) tap(e.x, e.y)
        }
        return true
    }

    private fun tap(x: Float, y: Float) {
        val m = menu ?: return
        if (y < navH) {
            if (x > width - 90 * dp) { send(Ble.HOLD); haptic() }                       // Done: leave the menu
            else if (x < 110 * dp && m.group >= 0) { send(Ble.BACK); haptic() }         // back: one level up
            return
        }
        for ((k, rc) in shown) if (rc.contains(x, y)) {
            if (k == 0) send(Ble.PRESS) else repeat(k) { send(Ble.RIGHT) }
            haptic(); return
        }
    }

    private fun haptic() = performHapticFeedback(HapticFeedbackConstants.CONFIRM)
}
