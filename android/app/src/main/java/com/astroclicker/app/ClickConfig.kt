package com.astroclicker.app

import android.content.Context
import org.json.JSONArray
import org.json.JSONObject
import java.util.Locale

/** Texto em português (lang 0) ou inglês (lang 1). */
fun tr(pt: String, en: String): String = if (ClickConfig.lang == 0) pt else en

/** Configurações do clicador, guardadas no aparelho e lidas pelo serviço. */
object ClickConfig {
    @Volatile var intervalMs: Long = 100L
    @Volatile var jitterMs: Long = 0L
    @Volatile var clickType: Int = 0      // 0 = toque, 1 = toque duplo, 2 = toque longo
    @Volatile var repeat: Int = 0         // 0 = até parar
    @Volatile var delayMs: Long = 3000L
    @Volatile var manual: Boolean = false // true = usa X e Y; false = usa o alvo na tela
    @Volatile var manualX: Int = 0
    @Volatile var manualY: Int = 0
    @Volatile var stopMin: Long = 0L      // 0 = nunca
    @Volatile var seqUse: Boolean = false
    @Volatile var schedUse: Boolean = false
    @Volatile var schedH: Int = 12
    @Volatile var schedM: Int = 0

    // aparência e idioma (não entram nos perfis)
    @Volatile var lang: Int = 0
    @Volatile var dark: Boolean = true

    /** Sequência de pontos: x, y, atraso depois do toque (ms). */
    val seq = ArrayList<IntArray>()

    private const val PREFS = "astroclicker"
    private const val PROFILES = "astroclicker_profiles"
    const val MAX_SEQ = 64

    fun toJson(): JSONObject {
        val o = JSONObject()
        o.put("interval", intervalMs)
        o.put("jitter", jitterMs)
        o.put("type", clickType)
        o.put("repeat", repeat)
        o.put("delay", delayMs)
        o.put("manual", manual)
        o.put("mx", manualX)
        o.put("my", manualY)
        o.put("stopMin", stopMin)
        o.put("seqUse", seqUse)
        o.put("schedUse", schedUse)
        o.put("schedH", schedH)
        o.put("schedM", schedM)
        val a = JSONArray()
        for (p in seq) {
            val e = JSONArray()
            e.put(p[0])
            e.put(p[1])
            e.put(p[2])
            a.put(e)
        }
        o.put("seq", a)
        return o
    }

    fun fromJson(o: JSONObject) {
        intervalMs = o.optLong("interval", 100L)
        jitterMs = o.optLong("jitter", 0L)
        clickType = o.optInt("type", 0)
        repeat = o.optInt("repeat", 0)
        delayMs = o.optLong("delay", 3000L)
        manual = o.optBoolean("manual", false)
        manualX = o.optInt("mx", 0)
        manualY = o.optInt("my", 0)
        stopMin = o.optLong("stopMin", 0L)
        seqUse = o.optBoolean("seqUse", false)
        schedUse = o.optBoolean("schedUse", false)
        schedH = o.optInt("schedH", 12)
        schedM = o.optInt("schedM", 0)
        seq.clear()
        val a = o.optJSONArray("seq")
        if (a != null) {
            for (i in 0 until a.length()) {
                if (seq.size >= MAX_SEQ) break
                val e = a.optJSONArray(i) ?: continue
                seq.add(intArrayOf(e.optInt(0), e.optInt(1), e.optInt(2, 100)))
            }
        }
    }

    fun load(ctx: Context) {
        val p = ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
        val s = p.getString("last", null)
        if (s != null) {
            try {
                fromJson(JSONObject(s))
            } catch (e: Exception) {
            }
        }
        lang = p.getInt("lang", if (Locale.getDefault().language == "pt") 0 else 1)
        dark = p.getBoolean("dark", true)
    }

    fun save(ctx: Context) {
        val e = ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE).edit()
        e.putString("last", toJson().toString())
        e.putInt("lang", lang)
        e.putBoolean("dark", dark)
        e.apply()
    }

    // ---------------------------------------------------------------- perfis
    fun profileNames(ctx: Context): List<String> {
        val p = ctx.getSharedPreferences(PROFILES, Context.MODE_PRIVATE)
        return p.all.keys.sorted()
    }

    fun saveProfile(ctx: Context, name: String) {
        ctx.getSharedPreferences(PROFILES, Context.MODE_PRIVATE)
            .edit().putString(name, toJson().toString()).apply()
    }

    fun loadProfile(ctx: Context, name: String): Boolean {
        val s = ctx.getSharedPreferences(PROFILES, Context.MODE_PRIVATE).getString(name, null)
            ?: return false
        return try {
            fromJson(JSONObject(s))
            true
        } catch (e: Exception) {
            false
        }
    }

    fun deleteProfile(ctx: Context, name: String) {
        ctx.getSharedPreferences(PROFILES, Context.MODE_PRIVATE).edit().remove(name).apply()
    }

    // ------------------------------------------------------------- histórico
    fun history(ctx: Context): List<String> {
        val s = ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE).getString("hist", "") ?: ""
        return if (s.isEmpty()) emptyList() else s.split("\n")
    }

    fun pushHistory(ctx: Context, line: String) {
        val list = ArrayList<String>()
        list.add(line)
        list.addAll(history(ctx))
        val cut = list.take(5)
        ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            .edit().putString("hist", cut.joinToString("\n")).apply()
    }
}
