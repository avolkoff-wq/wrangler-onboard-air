package air.wrangler

import android.graphics.Canvas
import android.graphics.Paint
import android.graphics.Path
import android.graphics.RectF

/**
 * The pictures of the menu cards (DinMeter 0.9.0, firmware icons.h): one 48 x 48 drawing per entry, coloured by its
 * group. Drawn natively here from the entry's label, the same shapes as on the DinMeter and in ui/screens/carousel_sim.html.
 */
object MenuIcons {
    private const val AMBER = 0xFFFFB020.toInt()
    private val GCOL = mapOf("SETUP" to 0xFFFFB020.toInt(), "SERVICE" to 0xFF7CC8F0.toInt(), "CONNECT" to 0xFF5B8CFF.toInt(),
        "SAFETY" to 0xFFFF6A4A.toInt(), "PUMP TUNING" to 0xFF5FD068.toInt(), "PRESETS" to 0xFFB4F03C.toInt())
    private val GROUP_OF = mapOf(
        "CALIBRATE GAUGE" to "SETUP", "LEARN TEST" to "SETUP", "UNITS" to "SETUP", "SCREEN" to "SETUP", "SOUND" to "SETUP", "REMOTE SOUND" to "SETUP", "DEMO MODE" to "SETUP",
        "SENSOR LIVE" to "SERVICE", "OUTPUT TEST" to "SERVICE", "COMPRESSOR HOURS" to "SERVICE", "FORGET LEARNING" to "SERVICE", "VERSION + VALUES" to "SERVICE",
        "BLUETOOTH" to "CONNECT", "REMOTE OFF" to "CONNECT", "UPDATE FROM REMOTE" to "CONNECT", "WIFI UPDATE + LOG" to "CONNECT", "WIFI PASSWORD" to "CONNECT",
        "FLOW OFFSET" to "PUMP TUNING", "OFFSET LIMIT" to "PUMP TUNING", "SETTLE TIME" to "PUMP TUNING", "RESET ALL" to "PRESETS")
    /** the colour of an entry's picture */
    fun color(label: String): Int = GCOL[label] ?: GCOL[GROUP_OF[label] ?: ""] ?: when (label) {
        "TYRE" -> 0xFFE8E8E8.toInt(); "EXIT", "BACK" -> 0xFFC8C8C8.toInt(); "MENU" -> AMBER; else -> GCOL["SAFETY"]!! }

    /** names for the small cards, about 7 letters (firmware ui_carousel.h shortEntry) */
    fun short(label: String): String = when (label) {
        "CALIBRATE GAUGE" -> "CALIB"; "LEARN TEST" -> "LEARN"; "SENSOR LIVE" -> "SENSOR"; "OUTPUT TEST" -> "OUTPUTS"; "DEMO MODE" -> "DEMO"
        "COMPRESSOR HOURS" -> "HOURS"; "FORGET LEARNING" -> "FORGET"; "VERSION + VALUES" -> "VERSION"; "WIFI UPDATE + LOG" -> "UPDATE"
        "WIFI PASSWORD" -> "WIFI PW"; "BLUETOOTH" -> "BT"; "VALVE FITTED" -> "VALVE"; "HOSE CHECK" -> "HOSES"; "RUN CHECK" -> "RUN CHK"
        "STUCK VALVE ALARM" -> "V ALARM"; "STUCK PUMP ALARM" -> "P ALARM"; "READ AUX3 VOLTS" -> "AUX3 V"; "ASK IF ENGINE OFF" -> "ENGINE?"
        "ENGINE ON VOLTS" -> "ENG V"; "HANG RESTART" -> "WDOG"; "AUX3 VOLT TRIM" -> "V TRIM"; "FLOW OFFSET" -> "OFFSET"; "OFFSET LIMIT" -> "LIMIT"
        "SETTLE TIME" -> "SETTLE"; "REMOTE SOUND" -> "R SOUND"; "REMOTE OFF" -> "R OFF"; "UPDATE FROM REMOTE" -> "R UPDATE"; "RESET ALL" -> "RESET"; "PUMP TUNING" -> "TUNING"; "ROUGH ROAD" -> "ROUGH"; "RECOVERY" -> "RECOV"
        else -> label
    }

    private val p = Paint(Paint.ANTI_ALIAS_FLAG)
    private val path = Path()
    private val r = RectF()

    /** the picture of [label] in the square (x, y, size); [card] = the card colour behind it (for the cut-outs) */
    fun draw(c: Canvas, label: String, x: Float, y: Float, size: Float, card: Int) {
        val col = color(label)
        c.save(); c.translate(x, y); c.scale(size / 48f, size / 48f)
        p.color = col; p.strokeWidth = 3.2f; p.strokeCap = Paint.Cap.ROUND; p.strokeJoin = Paint.Join.ROUND
        fun line(vararg v: Float, w: Float = 3.2f) {
            p.style = Paint.Style.STROKE; p.strokeWidth = w; path.reset(); path.moveTo(v[0], v[1])
            var i = 2; while (i + 1 < v.size) { path.lineTo(v[i], v[i + 1]); i += 2 }; c.drawPath(path, p)
        }
        fun ring(cx: Float, cy: Float, rad: Float) { p.style = Paint.Style.STROKE; p.strokeWidth = 3.2f; c.drawCircle(cx, cy, rad, p) }
        fun disc(cx: Float, cy: Float, rad: Float, k: Int = col) { p.style = Paint.Style.FILL; p.color = k; c.drawCircle(cx, cy, rad, p); p.color = col }
        fun arc(cx: Float, cy: Float, rad: Float, a0: Float, a1: Float) { p.style = Paint.Style.STROKE; p.strokeWidth = 3.2f; r.set(cx - rad, cy - rad, cx + rad, cy + rad); c.drawArc(r, a0, a1 - a0, false, p) }
        fun box(bx: Float, by: Float, bw: Float, bh: Float, rr: Float, k: Int = col) { p.style = Paint.Style.FILL; p.color = k; r.set(bx, by, bx + bw, by + bh); c.drawRoundRect(r, rr, rr, p); p.color = col }
        fun tri(vararg v: Float, k: Int = col) { p.style = Paint.Style.FILL; p.color = k; path.reset(); path.moveTo(v[0], v[1]); path.lineTo(v[2], v[3]); path.lineTo(v[4], v[5]); path.close(); c.drawPath(path, p); p.color = col }
        fun bolt(dx: Float, dy: Float, s: Float, k: Int) {
            tri(dx + 28 * s, dy + 4 * s, dx + 12 * s, dy + 27 * s, dx + 25 * s, dy + 27 * s, k = k)
            tri(dx + 23 * s, dy + 19 * s, dx + 36 * s, dy + 19 * s, dx + 19 * s, dy + 44 * s, k = k)
        }
        fun warn() { tri(34f, 25f, 47f, 47f, 21f, 47f, k = AMBER); box(32.8f, 31f, 2.6f, 9f, 0f, 0xFF000000.toInt()); box(32.8f, 42f, 2.6f, 2.8f, 0f, 0xFF000000.toInt()) }
        fun bowtie(x0: Float, x1: Float, cy: Float, hh: Float) { val m = (x0 + x1) / 2; tri(x0, cy - hh, m, cy, x0, cy + hh); tri(x1, cy - hh, m, cy, x1, cy + hh) }
        fun spokes(cx: Float, cy: Float, r0: Float, r1: Float, step: Int, w: Float) {
            for (a in 0 until 360 step step) { val t = Math.toRadians(a.toDouble()); val cs = Math.cos(t).toFloat(); val sn = Math.sin(t).toFloat()
                line(cx + cs * r0, cy + sn * r0, cx + cs * r1, cy + sn * r1, w = w) }
        }
        when (label) {
            "MENU" -> for (i in 0 until 3) for (j in 0 until 3) box(6f + i * 13, 6f + j * 13, 10f, 10f, 2.5f)
            "BACK" -> { line(40f, 24f, 10f, 24f); line(20f, 14f, 10f, 24f, 20f, 34f) }
            "SETUP" -> { ring(24f, 24f, 9f); spokes(24f, 24f, 13f, 19f, 45, 6f); ring(24f, 24f, 15f) }
            "SERVICE" -> { line(12f, 38f, 28f, 22f, w = 6f); ring(32f, 16f, 9f); box(31f, 4f, 10f, 10f, 0f, card) }
            "CONNECT" -> { arc(24f, 34f, 22f, 225f, 315f); arc(24f, 34f, 14f, 225f, 315f); disc(24f, 34f, 3f) }
            "SAFETY" -> { line(24f, 5f, 40f, 11f, 40f, 24f, 24f, 43f, 8f, 24f, 8f, 11f, 24f, 5f); line(16f, 24f, 22f, 30f, 32f, 18f) }
            "PUMP TUNING" -> { line(12f, 8f, 12f, 40f); line(24f, 8f, 24f, 40f); line(36f, 8f, 36f, 40f); box(7f, 26f, 10f, 6f, 2f); box(19f, 12f, 10f, 6f, 2f); box(31f, 30f, 10f, 6f, 2f) }
            "PRESETS" -> { arc(24f, 30f, 18f, 180f, 360f); line(24f, 30f, 13f, 18f); disc(24f, 30f, 3f); line(6f, 30f, 10f, 30f); line(38f, 30f, 42f, 30f); line(24f, 12f, 24f, 16f) }
            "TYRE" -> { ring(24f, 24f, 19f); ring(24f, 24f, 9f); spokes(24f, 24f, 19f, 23f, 30, 3.2f) }
            "EXIT" -> { line(26f, 8f, 10f, 8f, 10f, 40f, 26f, 40f); line(20f, 24f, 42f, 24f); line(34f, 16f, 42f, 24f, 34f, 32f) }
            "CALIBRATE GAUGE" -> { arc(24f, 28f, 18f, 180f, 360f); line(24f, 28f, 34f, 16f); line(8f, 28f, 40f, 28f) }
            "LEARN TEST" -> { line(6f, 40f, 16f, 28f, 26f, 32f, 42f, 10f); disc(16f, 28f, 2.5f); disc(26f, 32f, 2.5f); disc(42f, 10f, 2.5f) }
            "UNITS" -> { line(8f, 16f, 40f, 16f); line(32f, 9f, 40f, 16f, 32f, 23f); line(40f, 32f, 8f, 32f); line(16f, 25f, 8f, 32f, 16f, 39f) }
            "UPDATE FROM REMOTE" -> { box(4f, 8f, 14f, 32f, 4f); box(7f, 12f, 8f, 8f, 4f, card); line(22f, 24f, 38f, 24f); line(32f, 18f, 38f, 24f, 32f, 30f); box(40f, 14f, 6f, 20f, 2f) }
            "REMOTE OFF" -> { box(4f, 8f, 14f, 32f, 4f); box(7f, 12f, 8f, 8f, 4f, card); arc(33f, 26f, 11f, -60f, 240f); line(33f, 10f, 33f, 24f) }
            "REMOTE SOUND" -> { box(30f, 8f, 14f, 32f, 4f); box(33f, 12f, 8f, 8f, 4f, card); line(6f, 20f, 12f, 20f, 19f, 13f, 19f, 35f, 12f, 28f, 6f, 28f, 6f, 20f); arc(19f, 24f, 7f, -60f, 60f) }
            "SOUND" -> { line(8f, 19f, 16f, 19f, 26f, 10f, 26f, 38f, 16f, 29f, 8f, 29f, 8f, 19f); arc(26f, 24f, 9f, -60f, 60f); arc(26f, 24f, 16f, -60f, 60f) }
            "SCREEN" -> { box(8f, 12f, 32f, 22f, 4f); box(11f, 15f, 26f, 16f, 2f, card); arc(24f, 24f, 20f, 200f, 250f) }
            "DEMO MODE" -> tri(16f, 10f, 38f, 24f, 16f, 38f)
            "SENSOR LIVE" -> line(4f, 26f, 12f, 26f, 17f, 12f, 24f, 38f, 30f, 18f, 34f, 26f, 44f, 26f)
            "OUTPUT TEST" -> { box(6f, 14f, 15f, 20f, 3f); box(27f, 14f, 15f, 20f, 3f); disc(13.5f, 24f, 3f, card); disc(34.5f, 24f, 3f, card) }
            "COMPRESSOR HOURS" -> { ring(24f, 24f, 18f); line(24f, 12f, 24f, 24f, 32f, 30f) }
            "FORGET LEARNING" -> { line(10f, 14f, 38f, 14f); line(20f, 14f, 20f, 9f, 28f, 9f, 28f, 14f); line(13f, 14f, 16f, 40f, 32f, 40f, 35f, 14f); line(21f, 20f, 21f, 34f); line(27f, 20f, 27f, 34f) }
            "VERSION + VALUES" -> { ring(24f, 24f, 18f); disc(24f, 15f, 2.5f); line(24f, 22f, 24f, 34f) }
            "BLUETOOTH" -> line(14f, 15f, 32f, 32f, 24f, 40f, 24f, 8f, 32f, 16f, 14f, 33f)
            "WIFI UPDATE + LOG" -> { arc(24f, 30f, 20f, 225f, 315f); arc(24f, 30f, 12f, 225f, 315f); line(24f, 22f, 24f, 44f); line(17f, 37f, 24f, 44f, 31f, 37f) }
            "WIFI PASSWORD" -> { ring(15f, 24f, 8f); line(23f, 24f, 42f, 24f); line(36f, 24f, 36f, 31f); line(42f, 24f, 42f, 30f) }
            "VALVE FITTED" -> { bowtie(6f, 42f, 24f, 12f); line(24f, 24f, 24f, 8f); line(16f, 8f, 32f, 8f) }
            "HOSE CHECK" -> { p.style = Paint.Style.STROKE; p.strokeWidth = 5f; path.reset(); path.moveTo(6f, 34f); path.cubicTo(14f, 8f, 30f, 44f, 38f, 16f); c.drawPath(path, p); box(34f, 8f, 10f, 9f, 2f) }
            "RUN CHECK" -> { arc(24f, 28f, 18f, 180f, 360f); line(24f, 28f, 32f, 16f); line(14f, 40f, 20f, 46f, 32f, 34f) }
            "STUCK VALVE ALARM" -> { bowtie(4f, 30f, 20f, 10f); warn() }
            "STUCK PUMP ALARM" -> { box(4f, 10f, 24f, 18f, 4f); line(28f, 19f, 34f, 19f); line(8f, 28f, 8f, 34f); line(24f, 28f, 24f, 34f); warn() }
            "READ AUX3 VOLTS" -> bolt(0f, 0f, 1f, col)
            "ASK IF ENGINE OFF" -> { box(8f, 16f, 26f, 18f, 3f); line(34f, 22f, 40f, 22f, 40f, 30f, 34f, 30f); line(14f, 16f, 14f, 10f, 24f, 10f); line(21f, 10f, 21f, 16f) }
            "ENGINE ON VOLTS" -> { box(6f, 14f, 32f, 22f, 3f); line(38f, 21f, 42f, 21f, 42f, 29f, 38f, 29f); bolt(9f, 12f, 0.55f, card) }
            "HANG RESTART" -> { arc(24f, 24f, 16f, 40f, 330f); line(40f, 14f, 40f, 24f, 30f, 24f) }
            "AUX3 VOLT TRIM" -> { bolt(-6f, 0f, 0.8f, col); line(30f, 40f, 44f, 40f); box(34f, 35f, 6f, 10f, 2f) }
            "FLOW OFFSET" -> { line(6f, 34f, 42f, 34f); line(10f, 26f, 36f, 10f); line(28f, 10f, 36f, 10f, 36f, 18f); line(10f, 34f, 10f, 26f) }
            "OFFSET LIMIT" -> { line(6f, 30f, 30f, 30f); line(24f, 24f, 30f, 30f, 24f, 36f); line(38f, 10f, 38f, 40f) }
            "SETTLE TIME" -> { line(12f, 6f, 36f, 6f); line(12f, 42f, 36f, 42f); line(14f, 6f, 34f, 24f, 14f, 42f); line(34f, 6f, 14f, 24f, 34f, 42f) }
            "RESET ALL" -> { arc(24f, 24f, 16f, 60f, 340f); line(38f, 10f, 40f, 20f, 30f, 22f) }
            else -> ring(24f, 24f, 16f)
        }
        c.restore()
    }
}
