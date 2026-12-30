package air.wrangler

import android.graphics.RectF

/**
 * The glide of the carousel cards (DinMeter 0.9.0, firmware common/fx.h Tweener): each card has an id and a rest place;
 * when the rest place changes the card glides there from where it is now. Same timing as the DinMeter and the stock
 * M5 menu: a knob step moves with easeOutBack in 600 ms (the overshoot), the size follows with easeOutQuad in 400 ms.
 */
class CardTween {
    companion object {
        const val SPRING = 1; const val PRESS = 3; const val NONE = 0
        fun easeOutBack(t: Float): Float { val c1 = 1.70158f; val c3 = c1 + 1; val u = t - 1; return 1 + c3 * u * u * u + c1 * u * u }
        fun easeOutQuad(t: Float) = 1 - (1 - t) * (1 - t)
    }
    private class Move(val from: RectF, val to: RectF, var t0: Long, var anim: Int, var seen: Boolean = true)
    private val m = HashMap<Int, Move>()

    private fun dur(a: Int) = when (a) { SPRING -> 600L to 400L; PRESS -> 200L to 200L; else -> 0L to 0L }
    private fun value(k: Move, now: Long, out: RectF): RectF {
        val (pm, sm) = dur(k.anim)
        val dt = (now - k.t0).toFloat()
        val tp = if (pm > 0) (dt / pm).coerceIn(0f, 1f) else 1f
        val ts = if (sm > 0) (dt / sm).coerceIn(0f, 1f) else 1f
        val ep = if (k.anim == SPRING) easeOutBack(tp) else easeOutQuad(tp)
        val es = easeOutQuad(ts)
        val x = k.from.left + (k.to.left - k.from.left) * ep
        val y = k.from.top + (k.to.top - k.from.top) * ep
        val w = k.from.width() + (k.to.width() - k.from.width()) * es
        val h = k.from.height() + (k.to.height() - k.from.height()) * es
        out.set(x, y, x + maxOf(1f, w), y + maxOf(1f, h)); return out
    }

    fun begin() { for (k in m.values) k.seen = false }
    /** the rest place of card [id]; a new id appears there at once */
    fun set(id: Int, to: RectF, anim: Int, now: Long) {
        val k = m[id]
        if (k == null) { m[id] = Move(RectF(to), RectF(to), now, NONE); return }
        k.seen = true
        if (k.to != to) { val cur = value(k, now, RectF()); k.from.set(if (anim == NONE) to else cur); k.to.set(to); k.t0 = now; k.anim = anim }
    }
    fun end() { m.entries.removeAll { !it.value.seen } }
    fun clear() = m.clear()
    /** where card [id] is now (into [out]); null if unknown */
    fun at(id: Int, now: Long, out: RectF): RectF? = m[id]?.let { value(it, now, out) }
    /** how big the card is now against its rest size (1 = at rest) */
    fun scale(id: Int, now: Long): Float { val k = m[id] ?: return 1f; val r = value(k, now, RectF()); return if (k.to.width() > 0) r.width() / k.to.width() else 1f }
    fun busy(now: Long) = m.values.any { val (pm, sm) = dur(it.anim); now - it.t0 < maxOf(pm, sm) }
}
