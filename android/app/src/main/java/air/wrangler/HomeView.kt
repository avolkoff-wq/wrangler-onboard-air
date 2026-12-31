package air.wrangler

import android.content.Context
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.LinearGradient
import android.graphics.Paint
import android.graphics.RadialGradient
import android.graphics.RectF
import android.graphics.Shader
import android.graphics.Typeface
import android.view.View
import kotlin.math.abs
import kotlin.math.max
import kotlin.math.min

/**
 * The main screen, drawn natively for the phone (owner: "Apple style"). Everything comes from the DinMeter:
 * STATE (preset, target, live pressure, run state, error, armed) and the preset icon strokes. Nothing is decided here.
 *  idle   : the preset scene, its name, the target in big thin digits, the live line and what a start would do
 *  run    : a progress ring from the start pressure to the target with the live value, phase and time
 *  result : green Done / Already there / orange Off target
 *  error  : a red card with what happened and the live line pressure
 */
class HomeView(ctx: Context, private val onTurn: (Int) -> Unit = {}, private val onPress: () -> Unit = {}) : View(ctx) {
    // owner: swipe across the picture to change the mode, like flipping cards: one card per 70 dp, finger to the left =
    // the next card (the first small one, DinMeter 0.9.0: the knob clockwise), to the right = the one before; a haptic
    // tick each. A tap on a small card turns to it, a tap on the big MENU card opens the menu.
    private var downX = 0f; private var stepped = 0; private var swiping = false
    override fun onTouchEvent(e: android.view.MotionEvent): Boolean {
        val s = state ?: return false
        if (s.running || s.state == 8) return false          // not during a run or on an error
        val step = 70 * dp
        when (e.actionMasked) {
            android.view.MotionEvent.ACTION_DOWN -> { downX = e.x; stepped = 0; swiping = false; return true }
            android.view.MotionEvent.ACTION_MOVE -> {
                val want = ((downX - e.x) / step).toInt()
                if (want != 0) { swiping = true; parent.requestDisallowInterceptTouchEvent(true) }
                while (stepped < want) { onTurn(1); stepped++; performHapticFeedback(android.view.HapticFeedbackConstants.CLOCK_TICK) }
                while (stepped > want) { onTurn(-1); stepped--; performHapticFeedback(android.view.HapticFeedbackConstants.CLOCK_TICK) }
                return true
            }
            android.view.MotionEvent.ACTION_UP -> if (!swiping) tap(e.x, e.y)
        }
        return true
    }
    private fun tap(x: Float, y: Float) {
        val s = state ?: return
        for ((k, rc) in shownCards) if (rc.contains(x, y)) {
            if (k == 0) { if (ringNow(s) == MENU) { onPress(); performHapticFeedback(android.view.HapticFeedbackConstants.CONFIRM) } }
            else { repeat(k) { onTurn(1) }; performHapticFeedback(android.view.HapticFeedbackConstants.CLOCK_TICK) }
            return
        }
    }

    var state: Ble.State? = null
        set(v) { field = v; invalidate() }
    var iconStrokes: List<Frame.IconItem>? = null
        set(v) { field = v; invalidate() }
    var online = false
        set(v) { field = v; invalidate() }

    private val dp = resources.displayMetrics.density
    private val p = Paint(Paint.ANTI_ALIAS_FLAG)
    private val thin = Typeface.create("sans-serif-thin", Typeface.NORMAL)
    private val light = Typeface.create("sans-serif-light", Typeface.NORMAL)
    private val regular = Typeface.create("sans-serif", Typeface.NORMAL)
    private val medium = Typeface.create("sans-serif-medium", Typeface.NORMAL)
    private val r = RectF()
    private var ringShown = 0f   // eased progress

    companion object {
        val PRESETS = listOf("Highway", "Rough road", "Gravel", "Trail", "Rock", "Sand", "Recovery", "Custom")
        const val PURGE = 8   // the position after CUSTOM, with the valve fitted (firmware 0.8.5 sends it); not a preset
        const val MENU = 9    // the MENU card of the main carousel (firmware 0.9.0, STATE byte 58 bit 32)
        /** the main carousel as the DinMeter has it (ui_carousel.h ringList): the presets at or above the lowest target
         *  (0.5 bar with the valve), PURGE with the valve, MENU */
        fun ring(s: Ble.State): List<Int> {
            val min = if (s.purgeAvail) 0.5f else 0f
            val out = ArrayList<Int>()
            for (i in 0 until 8) if ((s.presets?.getOrNull(i) ?: 1f) >= min || i == s.preset) out.add(i)
            if (s.purgeAvail) out.add(PURGE)
            out.add(MENU)
            return out
        }
        fun ringNow(s: Ble.State) = if (s.menuSel) MENU else if (s.purge) PURGE else s.preset
        const val ORANGE = 0xFFFF9F0A.toInt(); const val BLUE = 0xFF0A84FF.toInt(); const val GREEN = 0xFF30D158.toInt()
        const val RED = 0xFFFF453A.toInt(); const val GREY = 0xFF8E8E93.toInt(); const val GREY2 = 0xFF48484A.toInt()
        const val YELLOW = 0xFFD7FF3A.toInt()
        // PState: IDLE, SETTLE, MEASURE, CAL_PULSE, MAIN, TOPUP, VENT, DONE, ERROR, PROBE (0.8.3)
        fun phase(s: Int) = when (s) { 1 -> "Settling"; 2 -> "Measuring"; 3 -> "Learning"; 4 -> "Pumping"; 5 -> "Top-up"; 6 -> "Venting"; 9 -> "Checking hoses"; else -> "" }
        // PErr: NONE, SENSOR, OVER, LEAK, TIMEOUT, LOW_P, LOW_V, VALVE, PUMP_ON, NO_HOSE, HOSE_OFF, WHEEL_OFF, VENT_FAST (0.8.3)
        // red = stop: SENSOR, OVER, VALVE, PUMP_ON; the rest are watch-outs
        fun errRed(e: Int) = e == 1 || e == 2 || e == 7 || e == 8
        fun error(e: Int) = when (e) {
            1 -> "Sensor fault" to "No valid signal from the pressure sensor"
            2 -> "Over 3.0 bar" to "Stopped: the pressure went over the limit"
            3 -> "No pressure rise" to "Leak, or the hose is not connected?"
            4 -> "Timeout" to "The run took longer than 8 minutes"
            5 -> "Pump up first" to "Learn deflate needs at least 1.5 bar"
            6 -> "Low voltage" to "AUX3 (controller power) sagged below 11.5 V"
            7 -> "Valve stuck open" to "Pressure falls while the valve is shut"
            8 -> "Compressor on" to "Runs without the controller. AUX4 (compressor start bypass) on? Else a relay is stuck"
            9 -> "Connect hoses" to "Air only in the manifold, no wheels on the line. Compressor not started"
            10 -> "Hose off?" to "Pressure fell while pumping. Check hoses and chucks"
            11 -> "Wheel off?" to "Line fills faster than at the start. A chuck came off a valve"
            12 -> "Vent too fast" to "Air leaves faster than learned. Check hoses and chucks"
            else -> "Error" to ""
        }
        fun mmss(ms: Long): String { val s = ms / 1000; return "%d:%02d".format(s / 60, s % 60) }
    }

    override fun onDraw(c: Canvas) {
        val s = state
        val w = width.toFloat(); val h = height.toFloat()
        c.drawColor(Color.BLACK)
        if (s == null) { centered(c, "Looking for WranglerAir", h / 2, 17f, GREY, regular); return }
        val running = s.running
        val accent = when {
            s.state == 8 -> if (errRed(s.err)) RED else ORANGE
            s.state == 7 -> if (s.offTarget) ORANGE else GREEN
            s.valve -> BLUE
            running -> ORANGE
            else -> 0xFF2C2C2E.toInt()
        }
        // soft glow of the state colour behind everything
        // soft glow of the state colour, only when there is a state to show; it fades out before the view's sides, so no
        // edge shows next to the knob (side by side on the unfolded Fold)
        if (accent != 0xFF2C2C2E.toInt()) {
            p.shader = RadialGradient(w / 2, h * 0.35f, min(max(w, h) * 0.75f, w * 0.6f), (accent and 0x00FFFFFF) or 0x55000000, Color.TRANSPARENT, Shader.TileMode.CLAMP)
            c.drawRect(0f, 0f, w, h, p); p.shader = null
        }

        when {
            s.state == 8 -> drawError(c, s, w, h)
            running -> drawRun(c, s, w, h, accent)
            else -> drawIdle(c, s, w, h)
        }
        if (!online) { p.color = 0x99000000.toInt(); c.drawRect(0f, 0f, w, h, p) }
        if (running || abs(ringShown - target(s)) > 0.002f) postInvalidateOnAnimation()
        else if (isShown) postInvalidateDelayed(40)   // the scene moves slowly (clouds, dashes, dust): 25 frames a second
    }

    private fun target(s: Ble.State): Float {
        val span = s.target - s.p0
        val cur = if (s.state == 4 || s.state == 5) s.est else s.bar
        return if (abs(span) < 0.01f) 1f else ((cur - s.p0) / span).coerceIn(0f, 1f)
    }

    // ---------- units: what the DinMeter shows (menu UNITS), 0.8.0 ----------
    private val psi get() = state?.psi == true
    private val UNIT get() = if (psi) "PSI" else "BAR"
    private fun n1(v: Float) = if (psi) "%.0f".format(v * 14.5038f) else "%.1f".format(v)
    private fun n2(v: Float) = if (psi) "%.0f".format(v * 14.5038f) else "%.2f".format(v)
    /** the target of a preset as the DinMeter has it (menu PRESETS, per tyre size); the live target when the table is not there */
    private fun presetTarget(s: Ble.State) = s.presets?.getOrNull(s.preset) ?: s.target

    // ---------- idle and results ----------
    // Jeep style (owner): heavy condensed capitals for the name, the numbers and the line under them
    private val jeepFont: Typeface = Typeface.create(Typeface.create("sans-serif-condensed", Typeface.BOLD), 800, false)
    private fun drawIdle(c: Canvas, s: Ble.State, w: Float, h: Float) {
        if (s.screen == 7) { val y0 = drawCard(c, s, w, h, null); idleBelow(c, s, w, h, y0); return }   // the CUSTOM editor
        val y0 = drawCarousel(c, s, w, h)
        when {
            s.menuSel -> menuBelow(c, s, w, h, y0)
            s.purge && s.screen == 0 -> purgeBelow(c, s, w, h, y0)
            else -> idleBelow(c, s, w, h, y0)
        }
    }

    // ---------- the main carousel (DinMeter 0.9.0) ----------
    private val tween = CardTween()
    private val shownCards = ArrayList<Pair<Int, RectF>>()   // what a tap can hit: k (0 big, 1.. small), its box
    private val rc = RectF()
    private val CARD = 0xFF1C1C1E.toInt()
    private fun shortName(mode: Int) = when (mode) { PURGE -> "PURGE"; MENU -> "MENU"; 1 -> "ROUGH"; 6 -> "RECOV"; else -> PRESETS.getOrElse(mode) { "" }.uppercase() }
    /** the big card and the small ones waiting below it, gliding when the knob moves; returns the y under them */
    private fun drawCarousel(c: Canvas, s: Ble.State, w: Float, h: Float): Float {
        val now = android.os.SystemClock.uptimeMillis()
        val m = 16 * dp; val gap = 10 * dp
        val cw = w - 2 * m
        val ch = min(cw * 0.56f, h * 0.36f)
        val mh = ch * 0.46f; val mw = (cw - 2 * gap) / 2.45f      // two and a bit, like the DinMeter
        val top = if (h > cw * 1.3f) ((h - ch - mh - 300 * dp) / 2).coerceAtLeast(4 * dp) else 4 * dp
        val ring = ring(s); val n = ring.size
        val cur = ring.indexOf(ringNow(s)).coerceAtLeast(0)
        fun slot(k: Int): RectF = when {
            k == 0 -> RectF(m, top, m + cw, top + ch)
            k == n - 1 && n > 2 -> RectF(w + gap, top, w + gap + mw, top + mh)
            else -> { val x = m + (k - 1) * (mw + gap); RectF(x, top + ch + 12 * dp, x + mw, top + ch + 12 * dp + mh) }
        }
        tween.begin()
        for (i in 0 until n) tween.set(ring[i], slot(((i - cur) % n + n) % n), CardTween.SPRING, now)
        tween.end()
        shownCards.clear()
        for (k in n - 1 downTo 0) {
            val i = (cur + k) % n; val mode = ring[i]
            val at = tween.at(mode, now, rc) ?: continue
            if (at.left > w || at.right < 0) continue
            val big = at.width() > (mw + cw) / 2                    // drawn as the big card once it is more than halfway there
            val rad = (if (big) 24f else 16f) * dp
            c.save()
            val clip = android.graphics.Path().apply { addRoundRect(at, rad, rad, android.graphics.Path.Direction.CW) }
            c.clipPath(clip)
            p.color = CARD; c.drawRect(at, p)
            val labelH = if (big) 0f else 24 * dp
            if (mode == MENU) {
                val q = min(at.height() - labelH, at.width()) * (if (big) 0.62f else 0.78f)
                MenuIcons.draw(c, "MENU", at.centerX() - q / 2, at.top + (at.height() - labelH - q) / 2, q, CARD)
            } else {
                c.translate(at.left, at.top)
                SceneArt.draw(c, mode, at.width(), at.height() - labelH, time = (now % 3_600_000L) / 1000f, air = mode == PURGE && s.purgeOpen)
                c.translate(-at.left, -at.top)
            }
            c.restore()
            p.style = Paint.Style.STROKE; p.strokeWidth = 1 * dp; p.color = 0x1AFFFFFF; c.drawRoundRect(at, rad, rad, p); p.style = Paint.Style.FILL
            if (!big && kotlin.math.abs(tween.scale(mode, now) - 1f) < 0.05f) {   // the label, at rest (it hides in motion, like the DinMeter)
                p.typeface = jeepFont; p.textSize = 14 * dp; p.letterSpacing = 0.06f; p.color = 0xFFC7C7CC.toInt()
                val t = shortName(mode); c.drawText(t, at.centerX() - p.measureText(t) / 2, at.bottom - 7 * dp, p); p.letterSpacing = 0f
            }
            if (k == 0 && online) {   // link capsule, top left in the big card
                p.typeface = medium; p.textSize = 12 * dp
                val lt = "Connected"; val lw = p.measureText(lt)
                r.set(at.left + 12 * dp, at.top + 12 * dp, at.left + 12 * dp + lw + 30 * dp, at.top + 36 * dp)
                p.color = 0x66000000; c.drawRoundRect(r, 12 * dp, 12 * dp, p)
                p.color = GREEN; c.drawCircle(r.left + 12 * dp, r.centerY(), 4 * dp, p)
                p.color = 0xFFEBEBF5.toInt(); c.drawText(lt, r.left + 22 * dp, r.centerY() + 4.3f * dp, p)
            }
            if (k == 0 && mode == MENU) {
                p.typeface = jeepFont; p.textSize = min(at.height() * 0.28f, 44 * dp); p.letterSpacing = 0.08f; p.color = 0xFFF5F5F7.toInt()
            }
            shownCards.add(k to RectF(at))
        }
        if (tween.busy(now)) postInvalidateOnAnimation()
        return top + ch + 12 * dp + mh - 16 * dp
    }
    /** MENU chosen on the main carousel: a press opens the menu */
    private fun menuBelow(c: Canvas, s: Ble.State, w: Float, h: Float, cardBottom: Float) {
        var y = dots(c, s, w, cardBottom)
        y += 44 * dp + centre(y, 30f, 38f)
        p.letterSpacing = 0.08f
        heavy { centeredF(c, "MENU", y, 34f, 0xFFF5F5F7.toInt()) }
        y += 40 * dp
        p.letterSpacing = 0.1f
        centeredF(c, "PRESS OR TAP THE CARD TO OPEN", y, 15f, GREY)
        p.letterSpacing = 0f
        y += 30 * dp
        centeredF(c, "NOW ${n1(max(0f, s.bar))} $UNIT", y, 15f, GREY)
    }
    /** the scene card on top of every main-screen mode (idle, run, result, error): one style everywhere (owner).
     *  tint: a colour laid over the scene (red on an error); returns the y under the card */
    private fun drawCard(c: Canvas, s: Ble.State, w: Float, h: Float, tint: Int?, running: Boolean = false, progress: Float = -1f, accent: Int = 0): Float {
        // the scene card (advisor: taller, hairline edge, the link state as a small capsule inside it)
        val m = 16 * dp
        val cw = w - 2 * m
        val ch = min(cw * 0.62f, h * 0.44f)
        // a tall column (the unfolded Fold, side by side with the knob): the card and the text under it as one block in the middle
        val top = if (h > cw * 1.3f) ((h - ch - 330 * dp) / 2).coerceAtLeast(4 * dp) else 4 * dp
        c.save()
        r.set(m, top, m + cw, top + ch)
        val clip = android.graphics.Path().apply { addRoundRect(r, 24 * dp, 24 * dp, android.graphics.Path.Direction.CW) }
        c.clipPath(clip); c.translate(m, top)
        SceneArt.draw(c, if (s.purge && s.state != 8) PURGE else s.preset, cw, ch, time = (android.os.SystemClock.uptimeMillis() % 3_600_000L) / 1000f, running = running || tint != null, progress = progress, accent = accent, air = s.purgeOpen)
        c.restore()
        p.style = Paint.Style.STROKE; p.strokeWidth = 1 * dp; p.color = 0x1AFFFFFF
        r.set(m, top, m + cw, top + ch); c.drawRoundRect(r, 24 * dp, 24 * dp, p); p.style = Paint.Style.FILL
        if (online) {   // link capsule, top left in the card
            p.typeface = medium; p.textSize = 12 * dp
            val lt = "Connected"; val lw = p.measureText(lt)
            r.set(m + 12 * dp, top + 12 * dp, m + 12 * dp + lw + 30 * dp, top + 36 * dp)
            p.color = 0x66000000; c.drawRoundRect(r, 12 * dp, 12 * dp, p)
            p.color = GREEN; c.drawCircle(r.left + 12 * dp, r.centerY(), 4 * dp, p)
            p.color = 0xFFEBEBF5.toInt(); c.drawText(lt, r.left + 22 * dp, r.centerY() + 4.3f * dp, p)
        }
        if (tint != null) { r.set(m, top, m + cw, top + ch); c.save(); c.clipPath(clip); p.color = tint; c.drawRect(r, p); c.restore() }
        return top + ch
    }
    /** page dots: eight presets and PURGE with the valve fitted, the swipe affordance; returns their y */
    private fun dots(c: Canvas, s: Ble.State, w: Float, cardBottom: Float): Float {
        // 0.9.0: no page dots, the small cards of the carousel show what comes next
        return cardBottom + 16 * dp
    }
    /** PURGE (DinMeter 0.8.4): the live line pressure; blue with the seconds left while the valve is held open */
    private fun purgeBelow(c: Canvas, s: Ble.State, w: Float, h: Float, cardBottom: Float) {
        var y = dots(c, s, w, cardBottom)
        val col = if (s.purgeOpen) 0xFF64D2FF.toInt() else 0xFFF5F5F7.toInt()
        y += 44 * dp + centre(y, 30f, 38f)
        p.letterSpacing = 0.08f
        heavy { centeredF(c, "PURGE", y, 34f, 0xFFF5F5F7.toInt()) }
        p.letterSpacing = 0f
        val numSize = numSize()
        y += numSize * 0.92f
        p.typeface = jeepFont; p.textSize = numSize; p.color = col; p.textScaleX = 0.9f
        val num = if (s.err == 1 && s.state == 8) "--" else n2(max(0f, s.bar))
        val nw = p.measureText(num)
        val pu = Paint(p).apply { textSize = numSize * 0.22f; color = GREY; letterSpacing = 0.08f; textScaleX = 1f; style = Paint.Style.FILL }
        val x0 = (w - nw - 8 * dp - pu.measureText(UNIT)) / 2
        heavy { c.drawText(num, x0, y, p) }
        p.textScaleX = 1f
        c.drawText(UNIT, x0 + nw + 8 * dp, y, pu)
        y += 34 * dp
        p.letterSpacing = 0.1f
        if (s.purgeOpen) pill(c, "VALVE OPEN  ${s.purgeLeft} S", y + 10 * dp, 0xFF64D2FF.toInt())
        else centeredF(c, if (s.purgeSpent) "RELEASE THE KNOB" else "VALVE CLOSED  ·  HOLD THE KNOB TO OPEN", y, 15f, GREY)
        p.letterSpacing = 0f
        if (s.demo || s.fake) centeredF(c, if (s.demo) "DEMO" else "FAKE SENSOR", h - 10 * dp, 13f, 0xFFFF2D9F.toInt())
    }
    private fun idleBelow(c: Canvas, s: Ble.State, w: Float, h: Float, cardBottom: Float) {
        var y = dots(c, s, w, cardBottom)
        if (s.screen == 7) { drawCustomEdit(c, s, w, y); return }
        // name: owner wants it big and heavy, Jeep style
        y += 44 * dp + centre(y, 30f, 38f)      // owner: the text block sits midway between the picture and the knob
        val name = PRESETS.getOrElse(s.preset) { "Preset" }.uppercase() +
            (if (s.preset == 7 && s.wheels < 4) "  ${s.wheels} WHEEL${if (s.wheels == 1) "" else "S"}" else "")
        p.letterSpacing = 0.08f
        heavy { centeredF(c, name, y, 34f, if (s.target < 0.8f) ORANGE else 0xFFF5F5F7.toInt()) }
        p.letterSpacing = 0f
        // target: big white heavy digits + BAR (advisor: one accent per state, no neon)
        val numSize = numSize()
        y += numSize * 0.92f
        p.typeface = jeepFont; p.textSize = numSize; p.color = 0xFFF5F5F7.toInt()
        val num = n1(presetTarget(s))
        p.textScaleX = 0.9f
        val nw = p.measureText(num)
        val pu = Paint(p).apply { textSize = numSize * 0.22f; color = GREY; letterSpacing = 0.08f; textScaleX = 1f; style = Paint.Style.FILL }
        val total = nw + 8 * dp + pu.measureText(UNIT)
        val x0 = (w - total) / 2
        heavy { c.drawText(num, x0, y, p) }
        p.textScaleX = 1f
        c.drawText(UNIT, x0 + nw + 8 * dp, y, pu)
        y += 34 * dp
        val (line, col) = when {
            s.state == 7 && s.inBand -> (if (psi) "ALREADY ON TARGET" else "ALREADY WITHIN 0.1 BAR") to GREEN
            s.state == 7 && s.offTarget -> "OFF TARGET: ${n2(s.staticBar)} $UNIT" to ORANGE
            s.state == 7 -> "DONE: ${n2(s.staticBar)} $UNIT IN ${mmss(s.runMs)}" to GREEN
            s.armStage == 2 -> (if (s.engLine == 0) "ENGINE OFF? PRESS AGAIN" else "${engine(s.engLine)}  ·  PRESS AGAIN") to RED
            s.armStage == 1 && s.engLine > 0 -> "${engine(s.engLine)}  ·  PRESS AGAIN" to (if (s.engLine == 1) RED else ORANGE)
            s.armStage == 1 -> "PRESS AGAIN TO START" to Color.WHITE
            s.noAir -> "NO PRESSURE  ·  CONNECT THE HOSE" to GREY
            abs(s.bar - s.target) <= 0.1f -> "NOW ${n1(s.bar)} $UNIT  ·  OK" to GREEN
            s.bar < s.target -> "NOW ${n1(s.bar)} $UNIT  ·  ▲ INFLATE" to ORANGE
            else -> "NOW ${n1(s.bar)} $UNIT  ·  ▼ DEFLATE" to BLUE
        }
        p.letterSpacing = 0.1f
        if (s.armStage > 0 || s.state == 7) pill(c, line, y, col) else centeredF(c, line, y, 15f, col)
        p.letterSpacing = 0f
        if (s.demo || s.fake) centeredF(c, if (s.demo) "DEMO" else "FAKE SENSOR", h - 10 * dp, 13f, 0xFFFF2D9F.toInt())
        else if (s.filters) centeredF(c, "CLEAN FILTERS", h - 10 * dp, 13f, ORANGE)
    }
    /** the engine line of the DinMeter while a start is armed with the compressor ahead */
    private fun engine(e: Int) = when (e) { 1 -> "ENGINE OFF"; 2 -> "NO VOLTAGE"; else -> "ENGINE ON?" }
    /** the CUSTOM editor (DinMeter screen CUSTOM): step 0 the pressure in 0.1 bar, step 1 the wheels on the line */
    private fun drawCustomEdit(c: Canvas, s: Ble.State, w: Float, y0: Float) {
        var y = y0 + 44 * dp + centre(y0, 24f, 62f)
        p.letterSpacing = 0.08f
        heavy { centeredF(c, if (s.customStep == 0) "CUSTOM PRESSURE" else "WHEELS ON THE LINE", y, 26f, 0xFF64D2FF.toInt()) }
        p.letterSpacing = 0f
        val numSize = numSize()
        y += numSize * 0.92f
        p.typeface = jeepFont; p.textSize = numSize; p.color = 0xFF64D2FF.toInt(); p.textScaleX = 0.9f
        val num = if (s.customStep == 0) n1(s.customEdit) else "${s.customWheels}"
        val unit = if (s.customStep == 0) UNIT else if (s.customWheels == 1) "WHEEL" else "WHEELS"
        val nw = p.measureText(num)
        val pu = Paint(p).apply { textSize = numSize * 0.22f; color = GREY; letterSpacing = 0.08f; textScaleX = 1f; style = Paint.Style.FILL }
        val x0 = (w - nw - 8 * dp - pu.measureText(unit)) / 2
        heavy { c.drawText(num, x0, y, p) }
        p.textScaleX = 1f
        c.drawText(unit, x0 + nw + 8 * dp, y, pu)
        // step dots: value, wheels
        y += 28 * dp
        for (k in 0..1) { p.color = if (k == s.customStep) 0xFF64D2FF.toInt() else 0xFF48484A.toInt(); r.set(w / 2 - 34 * dp + k * 38 * dp, y - 3 * dp, w / 2 - 4 * dp + k * 38 * dp, y + 3 * dp); c.drawRoundRect(r, 3 * dp, 3 * dp, p) }
        y += 30 * dp
        p.letterSpacing = 0.1f
        centeredF(c, if (s.customStep == 0) "TURN: 0.1 BAR  ·  PRESS: NEXT  ·  HOLD: CANCEL" else "TURN: WHEELS  ·  PRESS: OK  ·  HOLD: BACK", y, 13f, GREY)
        p.letterSpacing = 0f
    }
    /** how far to move the text block down so it sits midway between the dots line and the bottom of this view (the knob
     *  starts there): the block = the title's cap height, the big number and what follows it (dp) */
    private fun centre(dotsY: Float, titleSp: Float, tailDp: Float): Float {
        val numSize = numSize()
        val block = titleSp * 0.72f * dp + numSize * 0.92f + tailDp * dp
        val natural = 44 * dp - titleSp * 0.72f * dp          // the gap the layout leaves above the title without centring
        return (((height - dotsY) - block) / 2 - natural).coerceAtLeast(0f)
    }
    /** the big number: by the view, never over 100 dp (the unfolded Fold's tall column made it 190 dp) */
    private fun numSize() = minOf(height * 0.18f, width * 0.40f, 100 * dp)
    /** a heavier weight than Roboto Condensed Bold has: fill and a thin stroke of the same colour (advisor) */
    private inline fun heavy(f: () -> Unit) {
        p.style = Paint.Style.FILL_AND_STROKE; p.strokeWidth = p.textSize * 0.03f; p.strokeJoin = Paint.Join.MITER
        f()
        p.style = Paint.Style.FILL; p.strokeWidth = 0f
    }
    private fun centeredF(c: Canvas, t: String, y: Float, sp: Float, col: Int) {
        p.typeface = jeepFont; p.textSize = sp * dp; p.color = col
        var tw = p.measureText(t)
        if (tw > width - 24 * dp) { p.textSize *= (width - 24 * dp) / tw; tw = p.measureText(t) }
        if (p.style == Paint.Style.FILL_AND_STROKE) p.strokeWidth = p.textSize * 0.03f
        c.drawText(t, (width - tw) / 2, y, p)
    }

    // the icon strokes: the box is 52 units wide on the DinMeter; take the largest x reached as the box width
    private fun strokesBox(st: List<Frame.IconItem>): Float {
        var mx = 1f
        for (i in st) mx = max(mx, max(i.a, i.c) / 8f)
        return mx
    }

    // ---------- run ----------
    private fun drawRun(c: Canvas, s: Ble.State, w: Float, h: Float, accent: Int) {
        // the same card as idle (the Jeep drives), then the phase, the live value and a progress capsule (owner: one style)
        val goal = target(s)
        ringShown += (goal - ringShown) * 0.15f
        var y = drawCard(c, s, w, h, null, running = true, progress = ringShown, accent = accent) + 16 * dp
        y += 44 * dp + centre(y, 22f, 88f)      // the same line as the preset name on the idle screen
        p.letterSpacing = 0.14f
        heavy { centeredF(c, phase(s.state).uppercase() + "  ·  " + mmss(s.runMs), y, 22f, accent) }
        p.letterSpacing = 0f
        val est = s.state == 4 || s.state == 5
        val v = if (est) s.est else s.bar
        val numSize = numSize()
        y += numSize * 0.92f
        p.typeface = jeepFont; p.textSize = numSize; p.color = 0xFFF5F5F7.toInt(); p.textScaleX = 0.9f
        val num = n2(v)
        val nw = p.measureText(num)
        val pu = Paint(p).apply { textSize = numSize * 0.22f; color = GREY; letterSpacing = 0.08f; textScaleX = 1f; style = Paint.Style.FILL }
        val x0 = (w - nw - 8 * dp - pu.measureText(UNIT)) / 2
        heavy { c.drawText(num, x0, y, p) }
        p.textScaleX = 1f
        c.drawText(UNIT, x0 + nw + 8 * dp, y, pu)
        if (est) c.drawText("EST", x0 + nw + 8 * dp, y - numSize * 0.3f, pu)      // the tyre estimate while pumping
        // progress capsule from the start pressure to the target, the two numbers at its ends
        y += 26 * dp
        val bx0 = 32 * dp; val bx1 = w - 32 * dp; val bh = 6 * dp
        r.set(bx0, y, bx1, y + bh); p.color = 0xFF2C2C2E.toInt(); c.drawRoundRect(r, bh / 2, bh / 2, p)
        p.color = 0xFFF5F5F7.toInt(); c.drawRect(bx1 - 2 * dp, y - 3 * dp, bx1, y + bh + 3 * dp, p)   // the target tick
        r.set(bx0, y, bx0 + (bx1 - bx0) * ringShown.coerceIn(0.02f, 1f), y + bh); p.color = accent; c.drawRoundRect(r, bh / 2, bh / 2, p)
        y += bh + 22 * dp
        p.typeface = jeepFont; p.textSize = 14 * dp; p.color = GREY; p.letterSpacing = 0.08f
        c.drawText(n1(s.p0), bx0, y, p)
        val tt = "TARGET ${n1(s.target)}"; c.drawText(tt, bx1 - p.measureText(tt), y, p)
        p.letterSpacing = 0f
        y += 30 * dp
        p.letterSpacing = 0.1f; centeredF(c, "PRESS THE KNOB TO STOP", y, 13f, GREY); p.letterSpacing = 0f
    }

    // ---------- error ----------
    private fun drawError(c: Canvas, s: Ble.State, w: Float, h: Float) {
        // the same card with a light red wash (the Jeep stays grey), the title on the name line, the live line pressure on
        // the same baseline and size as the idle number, then one line of explanation and the hint
        val (title, sub) = error(s.err)
        val red = errRed(s.err)   // 0.8.3: red = stop (fault), orange = watch out (hoses, engine), like the DinMeter
        var y = drawCard(c, s, w, h, if (red) 0x4DFF2A1F else 0x4DFF9F0A) + 16 * dp
        y += 44 * dp + centre(y, 30f, 58f)
        p.letterSpacing = 0.08f
        heavy { centeredF(c, title.uppercase(), y, 30f, if (red) RED else ORANGE) }
        p.letterSpacing = 0f
        val numSize = numSize()
        y += numSize * 0.92f
        p.typeface = jeepFont; p.textSize = numSize; p.color = 0xFFF5F5F7.toInt(); p.textScaleX = 0.9f
        val num = n2(s.bar); val nw = p.measureText(num)
        val pu = Paint(p).apply { textSize = numSize * 0.22f; color = GREY; letterSpacing = 0.08f; textScaleX = 1f; style = Paint.Style.FILL }
        val x0 = (w - nw - 8 * dp - pu.measureText(UNIT)) / 2
        heavy { c.drawText(num, x0, y, p) }
        p.textScaleX = 1f; c.drawText(UNIT, x0 + nw + 8 * dp, y, pu)
        c.drawText("NOW", x0 + nw + 8 * dp, y - numSize * 0.3f, pu)
        y += 30 * dp
        p.letterSpacing = 0.06f; centeredF(c, sub.uppercase(), y, 13f, 0xFFFFB4AE.toInt())
        y += 24 * dp
        p.letterSpacing = 0.1f; centeredF(c, "PRESS: OK", y, 13f, GREY); p.letterSpacing = 0f
    }

    // ---------- text helpers ----------
    private fun centered(c: Canvas, t: String, y: Float, sp: Float, col: Int, tf: Typeface) {
        p.typeface = tf; p.textSize = sp * dp; p.color = col
        var tw = p.measureText(t)
        if (tw > width - 24 * dp) { p.textSize *= (width - 24 * dp) / tw; tw = p.measureText(t) }
        c.drawText(t, (width - tw) / 2, y, p)
    }
    private fun wrapped(c: Canvas, t: String, y0: Float, sp: Float, col: Int, maxW: Float) {
        p.typeface = regular; p.textSize = sp * dp; p.color = col
        val words = t.split(" "); var line = ""; var y = y0
        for (wd in words) {
            val cand = if (line.isEmpty()) wd else "$line $wd"
            if (p.measureText(cand) > maxW && line.isNotEmpty()) { c.drawText(line, (width - p.measureText(line)) / 2, y, p); y += sp * dp * 1.35f; line = wd }
            else line = cand
        }
        if (line.isNotEmpty()) c.drawText(line, (width - p.measureText(line)) / 2, y, p)
    }
    private fun pill(c: Canvas, t: String, y: Float, col: Int) {
        p.typeface = jeepFont; p.textSize = 18 * dp
        val tw = p.measureText(t); val ph = 40 * dp
        r.set((width - tw) / 2 - 20 * dp, y - ph * 0.7f, (width + tw) / 2 + 20 * dp, y + ph * 0.3f)
        p.color = (col and 0x00FFFFFF) or 0x33000000; c.drawRoundRect(r, ph / 2, ph / 2, p)
        p.color = col; c.drawText(t, (width - tw) / 2, y, p)
    }
}
