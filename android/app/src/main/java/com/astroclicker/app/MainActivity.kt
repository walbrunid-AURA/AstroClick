package com.astroclicker.app

import android.Manifest
import android.app.Activity
import android.content.Intent
import android.content.pm.PackageManager
import android.content.res.ColorStateList
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.provider.Settings
import android.text.InputType
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.widget.AdapterView
import android.widget.ArrayAdapter
import android.widget.Button
import android.widget.CheckBox
import android.widget.EditText
import android.widget.LinearLayout
import android.widget.RadioButton
import android.widget.ScrollView
import android.widget.Spinner
import android.widget.TextView
import android.widget.Toast
import java.net.HttpURLConnection
import java.net.URL

private class Pal(
    val bg: String,
    val card: String,
    val field: String,
    val fg: String,
    val muted: String,
    val accent: String
)

private val DARK = Pal("#1E1F26", "#272936", "#32354A", "#FFFFFF", "#9A9DB3", "#4F8CFF")
private val LIGHT = Pal("#F2F3F7", "#FFFFFF", "#E6E8F0", "#1D1E26", "#5D6075", "#2F6FE0")

private const val RELEASES_URL = "https://github.com/walbrunid-AURA/AstroClick/releases/latest"
private const val API_URL = "https://api.github.com/repos/walbrunid-AURA/AstroClick/releases/latest"

/** Painel completo do AstroClicker. Os toques são feitos pelo ClickService. */
class MainActivity : Activity() {

    private val ui = Handler(Looper.getMainLooper())
    private val pal: Pal get() = if (ClickConfig.dark) DARK else LIGHT

    private lateinit var status: TextView
    private lateinit var info: TextView
    private lateinit var tvCps: TextView
    private lateinit var tvHist: TextView
    private lateinit var setupCard: LinearLayout
    private lateinit var btnStart: Button
    private lateinit var btnStop: Button
    private lateinit var btnUpd: Button
    private lateinit var seqBox: LinearLayout
    private lateinit var profBox: LinearLayout

    private lateinit var etH: EditText
    private lateinit var etM: EditText
    private lateinit var etS: EditText
    private lateinit var etMs: EditText
    private lateinit var etJit: EditText
    private lateinit var spType: Spinner
    private lateinit var rbInf: RadioButton
    private lateinit var rbRep: RadioButton
    private lateinit var etRepeat: EditText
    private lateinit var rbTarget: RadioButton
    private lateinit var rbManual: RadioButton
    private lateinit var etX: EditText
    private lateinit var etY: EditText
    private lateinit var cbSeq: CheckBox
    private lateinit var etDelay: EditText
    private lateinit var etStopMin: EditText
    private lateinit var cbSched: CheckBox
    private lateinit var etSchH: EditText
    private lateinit var etSchM: EditText
    private lateinit var etProf: EditText

    private var shownSeqSize = -1
    private var shownHist = ""

    private val poll = object : Runnable {
        override fun run() {
            refresh()
            ui.postDelayed(this, 300L)
        }
    }

    // ------------------------------------------------------------ helpers
    private fun dp(v: Int): Int = (v * resources.displayMetrics.density).toInt()

    private fun fieldBg(): GradientDrawable {
        val g = GradientDrawable()
        g.cornerRadius = dp(8).toFloat()
        g.setColor(Color.parseColor(pal.field))
        return g
    }

    private fun label(t: String, sp: Float = 14f, color: String = pal.muted, bold: Boolean = false): TextView {
        val v = TextView(this)
        v.text = t
        v.textSize = sp
        v.setTextColor(Color.parseColor(color))
        if (bold) v.setTypeface(v.typeface, Typeface.BOLD)
        v.setPadding(0, dp(4), 0, dp(4))
        return v
    }

    private fun card(parent: LinearLayout, title: String): LinearLayout {
        val c = LinearLayout(this)
        c.orientation = LinearLayout.VERTICAL
        val bg = GradientDrawable()
        bg.cornerRadius = dp(16).toFloat()
        bg.setColor(Color.parseColor(pal.card))
        c.background = bg
        c.setPadding(dp(16), dp(14), dp(16), dp(16))
        val lp = LinearLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        )
        lp.topMargin = dp(12)
        c.layoutParams = lp
        if (title.isNotEmpty()) c.addView(label(title.uppercase(), 12f, pal.muted, true))
        parent.addView(c)
        return c
    }

    private fun row(parent: LinearLayout): LinearLayout {
        val r = LinearLayout(this)
        r.orientation = LinearLayout.HORIZONTAL
        r.gravity = Gravity.CENTER_VERTICAL
        parent.addView(r)
        return r
    }

    private fun numEdit(value: String): EditText {
        val e = EditText(this)
        e.inputType = InputType.TYPE_CLASS_NUMBER
        e.setText(value)
        e.setSelectAllOnFocus(true)
        e.gravity = Gravity.CENTER
        e.setSingleLine(true)
        e.setTextColor(Color.parseColor(pal.fg))
        e.background = fieldBg()
        e.setPadding(dp(6), dp(8), dp(6), dp(8))
        return e
    }

    /** Campo numérico com legenda embaixo, dividindo a linha em partes iguais. */
    private fun field(r: LinearLayout, caption: String, value: String): EditText {
        val col = LinearLayout(this)
        col.orientation = LinearLayout.VERTICAL
        col.gravity = Gravity.CENTER_HORIZONTAL
        val lp = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
        lp.marginEnd = dp(6)
        col.layoutParams = lp
        val e = numEdit(value)
        col.addView(
            e,
            LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT,
                ViewGroup.LayoutParams.WRAP_CONTENT
            )
        )
        col.addView(label(caption, 12f))
        r.addView(col)
        return e
    }

    private fun inlineEdit(r: LinearLayout, value: String, widthDp: Int): EditText {
        val e = numEdit(value)
        r.addView(e, LinearLayout.LayoutParams(dp(widthDp), ViewGroup.LayoutParams.WRAP_CONTENT))
        return e
    }

    private fun radio(r: LinearLayout, text: String): RadioButton {
        val b = RadioButton(this)
        b.text = text
        b.setTextColor(Color.parseColor(pal.fg))
        b.buttonTintList = ColorStateList.valueOf(Color.parseColor(pal.accent))
        r.addView(b)
        return b
    }

    private fun check(r: LinearLayout, text: String): CheckBox {
        val b = CheckBox(this)
        b.text = text
        b.setTextColor(Color.parseColor(pal.fg))
        b.buttonTintList = ColorStateList.valueOf(Color.parseColor(pal.accent))
        r.addView(b)
        return b
    }

    private fun exclusive(a: RadioButton, b: RadioButton, firstOn: Boolean) {
        a.isChecked = firstOn
        b.isChecked = !firstOn
        a.setOnClickListener {
            a.isChecked = true
            b.isChecked = false
        }
        b.setOnClickListener {
            b.isChecked = true
            a.isChecked = false
        }
    }

    private fun button(t: String, color: String, onClick: () -> Unit): Button {
        val b = Button(this)
        b.text = t
        b.isAllCaps = false
        b.setTextColor(Color.WHITE)
        val bg = GradientDrawable()
        bg.cornerRadius = dp(12).toFloat()
        bg.setColor(Color.parseColor(color))
        b.background = bg
        b.setOnClickListener { onClick() }
        return b
    }

    /** Texto pequeno e clicável (para listas). */
    private fun chip(t: String, color: String, onClick: () -> Unit): TextView {
        val v = TextView(this)
        v.text = t
        v.textSize = 14f
        v.setTextColor(Color.parseColor(color))
        v.setPadding(dp(12), dp(8), dp(12), dp(8))
        v.setOnClickListener { onClick() }
        return v
    }

    private fun spinner(items: List<String>): Spinner {
        val sp = Spinner(this)
        val fg = Color.parseColor(pal.fg)
        val cardColor = Color.parseColor(pal.card)
        val ad = object : ArrayAdapter<String>(this, android.R.layout.simple_spinner_item, items) {
            override fun getView(position: Int, convertView: View?, parent: ViewGroup): View {
                val v = super.getView(position, convertView, parent) as TextView
                v.setTextColor(fg)
                return v
            }

            override fun getDropDownView(position: Int, convertView: View?, parent: ViewGroup): View {
                val v = super.getDropDownView(position, convertView, parent) as TextView
                v.setTextColor(fg)
                v.setBackgroundColor(cardColor)
                return v
            }
        }
        ad.setDropDownViewResource(android.R.layout.simple_spinner_dropdown_item)
        sp.adapter = ad
        return sp
    }

    private fun EditText.num(default: Long): Long {
        return this.text.toString().trim().toLongOrNull() ?: default
    }

    // ------------------------------------------------------------ tela
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        ClickConfig.load(this)

        val root = LinearLayout(this)
        root.orientation = LinearLayout.VERTICAL
        root.setPadding(dp(18), dp(36), dp(18), dp(28))
        root.setBackgroundColor(Color.parseColor(pal.bg))

        root.addView(label("AstroClicker", 28f, pal.fg, true))
        status = label("", 15f, pal.fg, true)
        root.addView(status)

        btnUpd = button("", "#2ECC71") {
            startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(RELEASES_URL)))
        }
        btnUpd.visibility = View.GONE
        root.addView(btnUpd)

        // ---- ativação do serviço (some quando o serviço está ligado)
        setupCard = card(root, tr("Primeiro passo", "First step"))
        setupCard.addView(
            label(
                tr(
                    "Para tocar na tela, o AstroClicker precisa do serviço de Acessibilidade. " +
                        "Toque no botão, escolha AstroClicker na lista e ligue a chave.",
                    "To tap the screen, AstroClicker needs the Accessibility service. " +
                        "Tap the button, choose AstroClicker in the list and turn the switch on."
                )
            )
        )
        setupCard.addView(
            button(tr("Ativar o serviço de Acessibilidade", "Turn on the Accessibility service"), pal.accent) {
                startActivity(Intent(Settings.ACTION_ACCESSIBILITY_SETTINGS))
            }
        )
        setupCard.addView(
            label(tr("Se aparecer \"Acesso negado ao app\"", "If you see \"Access denied\""), 14f, pal.accent, true)
        )
        setupCard.addView(
            label(
                tr(
                    "Vá em Configurações > Apps > Gerenciar apps > AstroClicker, toque nos três pontos " +
                        "no canto e escolha \"Permitir configurações restritas\". Depois ative o serviço de novo.",
                    "Go to Settings > Apps > Manage apps > AstroClicker, tap the three dots in the corner " +
                        "and choose \"Allow restricted settings\". Then turn the service on again."
                ),
                13f
            )
        )

        // ---- iniciar / parar
        val cRun = card(root, "")
        val br = row(cRun)
        btnStart = button(tr("INICIAR", "START"), "#2ECC71") { startFromButton() }
        btnStop = button(tr("PARAR", "STOP"), "#E74C3C") { ClickService.instance?.stopClicking() }
        val lpA = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
        lpA.marginEnd = dp(6)
        val lpB = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
        lpB.marginStart = dp(6)
        br.addView(btnStart, lpA)
        br.addView(btnStop, lpB)
        info = label("", 15f, pal.fg, true)
        cRun.addView(info)
        tvCps = label("", 13f)
        cRun.addView(tvCps)
        cRun.addView(
            label(
                tr(
                    "Ao iniciar, o AstroClicker vai para o fundo. Abra o app onde quer clicar.",
                    "When you start, AstroClicker goes to the background. Open the app where you want to click."
                ),
                12f
            )
        )

        // ---- intervalo
        val cInt = card(root, tr("Intervalo entre cliques", "Click interval"))
        val r1 = row(cInt)
        etH = field(r1, tr("horas", "hours"), "0")
        etM = field(r1, "min", "0")
        etS = field(r1, tr("seg", "sec"), "0")
        etMs = field(r1, "ms", "100")
        val r2 = row(cInt)
        r2.addView(label(tr("Variação aleatória (ms):", "Random variation (ms):")))
        etJit = inlineEdit(r2, "0", 80)

        // ---- tipo de toque
        val cType = card(root, tr("Tipo de toque", "Tap type"))
        spType = spinner(
            listOf(
                tr("Toque simples", "Single tap"),
                tr("Toque duplo", "Double tap"),
                tr("Toque longo", "Long press")
            )
        )
        cType.addView(spType)

        // ---- repetição
        val cRep = card(root, tr("Repetição", "Repeat"))
        rbInf = radio(cRep, tr("Até eu parar", "Until I stop"))
        val rr = row(cRep)
        rbRep = radio(rr, tr("Repetir", "Repeat"))
        etRepeat = inlineEdit(rr, "100", 80)
        rr.addView(label(tr("  vezes", "  times")))
        exclusive(rbInf, rbRep, true)

        // ---- posição
        val cPos = card(root, tr("Posição do toque", "Tap position"))
        rbTarget = radio(cPos, tr("No círculo azul (alvo na tela)", "On the blue circle (on-screen target)"))
        val rp = row(cPos)
        rbManual = radio(rp, tr("Coordenadas", "Coordinates"))
        rp.addView(label(" X "))
        etX = inlineEdit(rp, "0", 70)
        rp.addView(label("  Y "))
        etY = inlineEdit(rp, "0", 70)
        exclusive(rbTarget, rbManual, true)
        cPos.addView(
            button(tr("Mostrar o alvo na tela", "Show the target on screen"), "#3A3D52") {
                val s = ClickService.instance
                if (s == null) {
                    Toast.makeText(this, tr("Ative o serviço primeiro.", "Turn the service on first."), Toast.LENGTH_LONG).show()
                } else {
                    s.showPanel()
                    Toast.makeText(
                        this,
                        tr("Arraste o círculo azul até o ponto desejado.", "Drag the blue circle to the spot you want."),
                        Toast.LENGTH_LONG
                    ).show()
                    moveTaskToBack(true)
                }
            }
        )

        // ---- sequência
        val cSeq = card(root, tr("Sequência de cliques", "Click sequence"))
        cbSeq = check(cSeq, tr("Usar a sequência (em vez de um ponto)", "Use the sequence (instead of one point)"))
        cSeq.addView(
            label(
                tr(
                    "Cada ponto usa o intervalo definido quando foi adicionado.",
                    "Each point uses the interval that was set when it was added."
                ),
                12f
            )
        )
        seqBox = LinearLayout(this)
        seqBox.orientation = LinearLayout.VERTICAL
        cSeq.addView(seqBox)
        val rs = row(cSeq)
        val btnAddPts = button(tr("Adicionar pontos", "Add points"), pal.accent) {
            val s = ClickService.instance
            if (s == null) {
                Toast.makeText(this, tr("Ative o serviço primeiro.", "Turn the service on first."), Toast.LENGTH_LONG).show()
            } else {
                s.showPanel()
                Toast.makeText(
                    this,
                    tr(
                        "Arraste o círculo azul até o ponto e toque em + no painel. Repita para cada ponto.",
                        "Drag the blue circle to the spot and tap + on the panel. Repeat for each point."
                    ),
                    Toast.LENGTH_LONG
                ).show()
                moveTaskToBack(true)
            }
        }
        val btnClr = button(tr("Limpar", "Clear"), "#3A3D52") {
            ClickConfig.seq.clear()
            ClickConfig.save(this)
            refreshSeq()
        }
        val lpS1 = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 2f)
        lpS1.marginEnd = dp(6)
        val lpS2 = LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
        rs.addView(btnAddPts, lpS1)
        rs.addView(btnClr, lpS2)

        // ---- tempo
        val cTime = card(root, tr("Tempo", "Timing"))
        val rd = row(cTime)
        rd.addView(label(tr("Atraso inicial (s, mínimo 1):", "Start delay (s, minimum 1):")))
        etDelay = inlineEdit(rd, "3", 60)
        val rm = row(cTime)
        rm.addView(label(tr("Parar após (min, 0 = nunca):", "Stop after (min, 0 = never):")))
        etStopMin = inlineEdit(rm, "0", 60)
        val rsch = row(cTime)
        cbSched = check(rsch, tr("Iniciar às", "Start at"))
        etSchH = inlineEdit(rsch, "12", 50)
        rsch.addView(label(" : "))
        etSchM = inlineEdit(rsch, "0", 50)
        cTime.addView(
            label(
                tr(
                    "Com horário marcado, o atraso inicial é ignorado e o app espera até lá.",
                    "With a scheduled time, the start delay is ignored and the app waits until then."
                ),
                12f
            )
        )

        // ---- perfis
        val cProf = card(root, tr("Perfis salvos", "Saved profiles"))
        val rn = row(cProf)
        etProf = EditText(this)
        etProf.inputType = InputType.TYPE_CLASS_TEXT
        etProf.setSingleLine(true)
        etProf.hint = tr("Nome do perfil", "Profile name")
        etProf.setHintTextColor(Color.parseColor(pal.muted))
        etProf.setTextColor(Color.parseColor(pal.fg))
        etProf.background = fieldBg()
        etProf.setPadding(dp(10), dp(8), dp(10), dp(8))
        rn.addView(etProf, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
        rn.addView(chip(tr("Salvar", "Save"), pal.accent) { saveProfile() })
        profBox = LinearLayout(this)
        profBox.orientation = LinearLayout.VERTICAL
        cProf.addView(profBox)

        // ---- estatísticas
        val cStat = card(root, tr("Estatísticas", "Statistics"))
        tvHist = label("", 13f, pal.fg)
        cStat.addView(tvHist)

        // ---- configurações
        val cSet = card(root, tr("Configurações", "Settings"))
        val rl = row(cSet)
        rl.addView(label(tr("Idioma:  ", "Language:  ")))
        val spLang = spinner(listOf("Português", "English"))
        spLang.setSelection(ClickConfig.lang, false)
        rl.addView(spLang)
        spLang.onItemSelectedListener = object : AdapterView.OnItemSelectedListener {
            override fun onItemSelected(p: AdapterView<*>?, v: View?, pos: Int, id: Long) {
                if (pos != ClickConfig.lang) {
                    collect()
                    ClickConfig.lang = pos
                    ClickConfig.save(this@MainActivity)
                    recreate()
                }
            }

            override fun onNothingSelected(p: AdapterView<*>?) {}
        }
        val rt = row(cSet)
        rt.addView(label(tr("Tema:  ", "Theme:  ")))
        val spTheme = spinner(listOf(tr("Escuro", "Dark"), tr("Claro", "Light")))
        spTheme.setSelection(if (ClickConfig.dark) 0 else 1, false)
        rt.addView(spTheme)
        spTheme.onItemSelectedListener = object : AdapterView.OnItemSelectedListener {
            override fun onItemSelected(p: AdapterView<*>?, v: View?, pos: Int, id: Long) {
                val wantDark = pos == 0
                if (wantDark != ClickConfig.dark) {
                    collect()
                    ClickConfig.dark = wantDark
                    ClickConfig.save(this@MainActivity)
                    recreate()
                }
            }

            override fun onNothingSelected(p: AdapterView<*>?) {}
        }

        root.addView(
            label(
                tr(
                    "Segurança: o serviço só faz toques e não lê o que está na tela. " +
                        "Para desativar tudo, desligue o AstroClicker em Configurações > Acessibilidade.",
                    "Security: the service only performs taps and does not read what is on screen. " +
                        "To turn everything off, disable AstroClicker in Settings > Accessibility."
                ),
                12f
            )
        )

        val scroll = ScrollView(this)
        scroll.setBackgroundColor(Color.parseColor(pal.bg))
        scroll.addView(root)
        setContentView(scroll)

        populate()
        refreshSeq()
        refreshProfiles()
        checkUpdate()
    }

    // ---------------------------------------------------- estado <-> campos
    private fun populate() {
        val t = ClickConfig.intervalMs
        etH.setText((t / 3600000L).toString())
        etM.setText(((t / 60000L) % 60L).toString())
        etS.setText(((t / 1000L) % 60L).toString())
        etMs.setText((t % 1000L).toString())
        etJit.setText(ClickConfig.jitterMs.toString())
        spType.setSelection(ClickConfig.clickType.coerceIn(0, 2))
        exclusive(rbInf, rbRep, ClickConfig.repeat == 0)
        etRepeat.setText((if (ClickConfig.repeat > 0) ClickConfig.repeat else 100).toString())
        exclusive(rbTarget, rbManual, !ClickConfig.manual)
        etX.setText(ClickConfig.manualX.toString())
        etY.setText(ClickConfig.manualY.toString())
        cbSeq.isChecked = ClickConfig.seqUse
        etDelay.setText((ClickConfig.delayMs / 1000L).toString())
        etStopMin.setText(ClickConfig.stopMin.toString())
        cbSched.isChecked = ClickConfig.schedUse
        etSchH.setText(ClickConfig.schedH.toString())
        etSchM.setText(ClickConfig.schedM.toString())
    }

    private fun collect() {
        val total = etH.num(0L) * 3600000L + etM.num(0L) * 60000L + etS.num(0L) * 1000L + etMs.num(0L)
        ClickConfig.intervalMs = if (total < 30L) 30L else total
        ClickConfig.jitterMs = etJit.num(0L)
        ClickConfig.clickType = spType.selectedItemPosition
        ClickConfig.repeat = if (rbRep.isChecked) {
            val n = etRepeat.num(1L)
            (if (n < 1L) 1L else n).toInt()
        } else {
            0
        }
        val d = etDelay.num(3L)
        ClickConfig.delayMs = (if (d < 1L) 1L else d) * 1000L
        ClickConfig.manual = rbManual.isChecked
        ClickConfig.manualX = etX.num(0L).toInt()
        ClickConfig.manualY = etY.num(0L).toInt()
        ClickConfig.stopMin = etStopMin.num(0L)
        ClickConfig.seqUse = cbSeq.isChecked
        ClickConfig.schedUse = cbSched.isChecked
        ClickConfig.schedH = etSchH.num(12L).toInt().coerceIn(0, 23)
        ClickConfig.schedM = etSchM.num(0L).toInt().coerceIn(0, 59)
        ClickConfig.save(this)
    }

    // ---------------------------------------------------------- listas
    private fun refreshSeq() {
        seqBox.removeAllViews()
        for (i in ClickConfig.seq.indices) {
            val p = ClickConfig.seq[i]
            val r = row(seqBox)
            val t = label("${i + 1}:  X=${p[0]}  Y=${p[1]}  -  ${p[2]} ms", 14f, pal.fg)
            r.addView(t, LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f))
            r.addView(chip("✕", "#E74C3C") {
                if (i < ClickConfig.seq.size) {
                    ClickConfig.seq.removeAt(i)
                    ClickConfig.save(this)
                    refreshSeq()
                }
            })
        }
        shownSeqSize = ClickConfig.seq.size
    }

    private fun refreshProfiles() {
        profBox.removeAllViews()
        for (name in ClickConfig.profileNames(this)) {
            val r = row(profBox)
            r.addView(
                label(name, 14f, pal.fg),
                LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f)
            )
            r.addView(chip(tr("Carregar", "Load"), pal.accent) { loadProfile(name) })
            r.addView(chip("✕", "#E74C3C") {
                ClickConfig.deleteProfile(this, name)
                refreshProfiles()
            })
        }
    }

    private fun saveProfile() {
        val name = etProf.text.toString().trim()
        if (name.isEmpty()) {
            Toast.makeText(this, tr("Digite um nome para o perfil.", "Type a name for the profile."), Toast.LENGTH_SHORT).show()
            return
        }
        collect()
        ClickConfig.saveProfile(this, name)
        refreshProfiles()
        Toast.makeText(this, tr("Perfil salvo.", "Profile saved."), Toast.LENGTH_SHORT).show()
    }

    private fun loadProfile(name: String) {
        if (ClickConfig.loadProfile(this, name)) {
            populate()
            refreshSeq()
            ClickConfig.save(this)
            etProf.setText(name)
            Toast.makeText(this, tr("Perfil carregado.", "Profile loaded."), Toast.LENGTH_SHORT).show()
        }
    }

    // ------------------------------------------------------ iniciar / atualizar
    private fun startFromButton() {
        val s = ClickService.instance
        if (s == null) {
            Toast.makeText(
                this,
                tr("Ative o serviço de Acessibilidade primeiro.", "Turn on the Accessibility service first."),
                Toast.LENGTH_LONG
            ).show()
            return
        }
        collect()
        if (ClickConfig.seqUse && ClickConfig.seq.isEmpty()) {
            Toast.makeText(
                this,
                tr("Adicione pelo menos um ponto à sequência.", "Add at least one point to the sequence."),
                Toast.LENGTH_LONG
            ).show()
            return
        }
        if (Build.VERSION.SDK_INT >= 33 &&
            checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED
        ) {
            requestPermissions(arrayOf(Manifest.permission.POST_NOTIFICATIONS), 1)
        }
        s.startClicking()
        val msg = if (ClickConfig.schedUse) {
            tr(
                "Começa às %02d:%02d.".format(ClickConfig.schedH, ClickConfig.schedM),
                "Starts at %02d:%02d.".format(ClickConfig.schedH, ClickConfig.schedM)
            )
        } else {
            tr(
                "Os cliques começam em ${ClickConfig.delayMs / 1000L} s.",
                "Clicks start in ${ClickConfig.delayMs / 1000L} s."
            )
        }
        Toast.makeText(this, msg, Toast.LENGTH_SHORT).show()
        moveTaskToBack(true)
    }

    private fun currentBuild(): Int {
        return try {
            packageManager.getPackageInfo(packageName, 0).versionCode
        } catch (e: Exception) {
            0
        }
    }

    private fun checkUpdate() {
        val cur = currentBuild()
        Thread {
            try {
                val c = URL(API_URL).openConnection() as HttpURLConnection
                c.connectTimeout = 8000
                c.readTimeout = 8000
                c.setRequestProperty("Accept", "application/vnd.github+json")
                val body = c.inputStream.bufferedReader().use { it.readText() }
                val m = Regex("AstroClicker build (\\d+)").find(body)
                val v = m?.groupValues?.get(1)?.toIntOrNull() ?: 0
                if (v > cur) {
                    runOnUiThread {
                        if (!isFinishing) {
                            btnUpd.text = tr(
                                "Atualização disponível (build $v) - abrir página",
                                "Update available (build $v) - open page"
                            )
                            btnUpd.visibility = View.VISIBLE
                        }
                    }
                }
            } catch (e: Exception) {
                // sem internet ou repositório privado: ignora
            }
        }.start()
    }

    // ------------------------------------------------------------ atualização da tela
    private fun refresh() {
        val s = ClickService.instance
        val on = s != null
        status.text = if (on) tr("Serviço ativo", "Service on") else tr("Serviço desligado", "Service off")
        status.setTextColor(Color.parseColor(if (on) "#2ECC71" else "#E74C3C"))
        setupCard.visibility = if (on) View.GONE else View.VISIBLE

        val running = s?.running == true
        val clicks = s?.clicks ?: 0
        val waiting = if (s != null && running && s.phase == 1) s.waitLeftSec() else -1L
        info.text = when {
            waiting >= 0L -> tr("Aguardando $waiting s para começar", "Waiting $waiting s to start")
            running -> tr("Rodando...  |  Cliques: $clicks", "Running...  |  Clicks: $clicks")
            else -> tr("Parado  |  Cliques: $clicks", "Stopped  |  Clicks: $clicks")
        }
        val cps = s?.cps() ?: 0.0
        tvCps.text = tr("Cliques por segundo: ", "Clicks per second: ") + String.format("%.1f", cps)
        btnStart.isEnabled = on && !running
        btnStop.isEnabled = running
        btnStart.alpha = if (btnStart.isEnabled) 1f else 0.4f
        btnStop.alpha = if (btnStop.isEnabled) 1f else 0.4f

        if (shownSeqSize != ClickConfig.seq.size) refreshSeq()

        val h = ClickConfig.history(this)
        val txt = tr("Últimas sessões:", "Last sessions:") + "\n" +
            (if (h.isEmpty()) "  " + tr("(nenhuma)", "(none)") else h.joinToString("\n") { "  $it" })
        if (txt != shownHist) {
            shownHist = txt
            tvHist.text = txt
        }
    }

    override fun onResume() {
        super.onResume()
        ui.post(poll)
    }

    override fun onPause() {
        ui.removeCallbacks(poll)
        super.onPause()
    }
}
