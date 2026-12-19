"""
AstroClicker - versao para macOS e Linux.
Requer: pip install pynput  (e tkinter instalado).

Como usar:
  1. Ajuste o intervalo, o botao do mouse e o tipo de clique.
  2. Clique em INICIAR ou aperte a tecla de atalho (padrao: F6).
  3. Para parar: aperte o atalho de novo, clique em PARAR,
     ou jogue o mouse no canto superior esquerdo da tela (0,0).

Recursos: sequencia de pontos, perfis salvos, parar apos X min / iniciar em
horario, atalho livre, estatisticas, aviso de atualizacao, tema claro/escuro,
Portugues e English.
"""

import json
import random
import re
import sys
import threading
import time
import tkinter as tk
import urllib.request
import webbrowser
from pathlib import Path
from tkinter import ttk, messagebox

try:
    from pynput import keyboard as _pk
    from pynput import mouse as _pm
except ImportError:
    print("Falta instalar a biblioteca pynput. Rode:  pip install pynput")
    sys.exit(1)

BUILD_NUMBER = 0  # trocado automaticamente pelo build do GitHub
RELEASES_URL = "https://github.com/walbrunid-AURA/AstroClick/releases/latest"
API_URL = "https://api.github.com/repos/walbrunid-AURA/AstroClick/releases/latest"
CONFIG_PATH = Path.home() / ".astroclicker" / "config.json"
MAX_SEQ = 64

_mouse = _pm.Controller()
_BUTTONS = [_pm.Button.left, _pm.Button.right, _pm.Button.middle]

# ------------------------------------------------------------- teclado global
_pressed = set()
_capture = {"on": False, "key": None}


def key_spec(key):
    """Transforma uma tecla do pynput em texto, ex.: 'key:f6' ou 'char:a'."""
    if isinstance(key, _pk.Key):
        return "key:" + key.name
    ch = getattr(key, "char", None)
    if ch:
        return "char:" + ch.lower()
    vk = getattr(key, "vk", None)
    if vk is not None:
        return "vk:%d" % vk
    return None


def spec_label(spec):
    kind, _, val = spec.partition(":")
    return ("VK " + val) if kind == "vk" else val.upper()


def _on_press(key):
    spec = key_spec(key)
    if spec is None:
        return
    _pressed.add(spec)
    if _capture["on"] and _capture["key"] is None:
        _capture["key"] = spec


def _on_release(key):
    spec = key_spec(key)
    if spec is not None:
        _pressed.discard(spec)


_listener = _pk.Listener(on_press=_on_press, on_release=_on_release)
_listener.daemon = True
_listener.start()


def get_cursor_pos():
    x, y = _mouse.position
    return int(x), int(y)


def set_cursor_pos(x, y):
    _mouse.position = (int(x), int(y))


def mouse_click(button_index):
    _mouse.click(_BUTTONS[button_index])


def key_is_down(spec):
    return spec in _pressed


# ------------------------------------------------------------------- textos
STR = {
    "subtitle": ("Cliques automáticos com atalho global", "Auto clicker with a global hotkey"),
    "interval": ("INTERVALO ENTRE CLIQUES", "CLICK INTERVAL"),
    "hours": ("horas", "hours"), "min": ("min", "min"), "sec": ("seg", "sec"), "ms": ("ms", "ms"),
    "jitter": ("Variação aleatória (ms):", "Random variation (ms):"),
    "click": ("CLIQUE", "CLICK"),
    "button": ("Botão:", "Button:"),
    "buttons": (["Esquerdo", "Direito", "Meio"], ["Left", "Right", "Middle"]),
    "type": ("Tipo:", "Type:"),
    "types": (["Simples", "Duplo"], ["Single", "Double"]),
    "repeat_g": ("REPETIÇÃO", "REPEAT"),
    "until": ("Até eu parar", "Until I stop"),
    "repeat": ("Repetir", "Repeat"),
    "times": ("vezes", "times"),
    "pos_g": ("POSIÇÃO DO CLIQUE", "CLICK POSITION"),
    "at_mouse": ("Onde o mouse estiver", "Wherever the mouse is"),
    "fixed": ("Posição fixa", "Fixed position"),
    "undef": ("(não definida)", "(not set)"),
    "capture": ("Capturar (3s)", "Capture (3s)"),
    "poswait": ("Posicione o mouse... {n}", "Move the mouse... {n}"),
    "hot_g": ("ATALHO E ATRASO", "HOTKEY AND DELAY"),
    "hotkey": ("Tecla iniciar/parar:", "Start/stop key:"),
    "presskey": ("Aperte uma tecla...", "Press a key..."),
    "delay": ("Atraso inicial (s):", "Start delay (s):"),
    "start": ("INICIAR", "START"),
    "stop": ("PARAR", "STOP"),
    "idle": ("Parado  |  Cliques: {n}", "Stopped  |  Clicks: {n}"),
    "run": ("Rodando...  |  Cliques: {n}", "Running...  |  Clicks: {n}"),
    "wait": ("Aguardando para começar ({n} s)...", "Waiting to start ({n} s)..."),
    "hint": ("O atalho inicia/para. Mouse no canto (0,0) também para.",
             "The hotkey starts/stops. Mouse at corner (0,0) also stops."),
    "seq_g": ("SEQUÊNCIA DE CLIQUES", "CLICK SEQUENCE"),
    "seq_use": ("Usar a sequência (em vez de um ponto)", "Use the sequence (instead of one point)"),
    "seq_add": ("Adicionar ponto (3s)", "Add point (3s)"),
    "seq_del": ("Remover", "Remove"),
    "seq_clr": ("Limpar", "Clear"),
    "seq_hint": ("Cada ponto usa o intervalo definido ao adicioná-lo.",
                 "Each point uses the interval set when it was added."),
    "prof_g": ("PERFIS SALVOS", "SAVED PROFILES"),
    "save": ("Salvar", "Save"), "load": ("Carregar", "Load"), "delete": ("Excluir", "Delete"),
    "prof_name": ("Digite um nome para o perfil.", "Type a name for the profile."),
    "prof_nf": ("Perfil não encontrado.", "Profile not found."),
    "sch_g": ("PARAR SOZINHO E AGENDAR", "AUTO-STOP AND SCHEDULE"),
    "stopmin": ("Parar após (min, 0 = nunca):", "Stop after (min, 0 = never):"),
    "sched": ("Iniciar às", "Start at"),
    "stat_g": ("ESTATÍSTICAS", "STATISTICS"),
    "cps": ("Cliques por segundo: {v:.1f}", "Clicks per second: {v:.1f}"),
    "last": ("Últimas sessões:", "Last sessions:"),
    "session": ("{n} cliques em {s} s ({c:.1f}/s)", "{n} clicks in {s} s ({c:.1f}/s)"),
    "none": ("(nenhuma)", "(none)"),
    "lang": ("Idioma:", "Language:"),
    "theme_dark": ("Tema: escuro", "Theme: dark"),
    "theme_light": ("Tema: claro", "Theme: light"),
    "update": ("Atualização disponível (build {v}) - abrir página",
               "Update available (build {v}) - open page"),
    "err": ("Erro", "Error"),
    "invalid": ("Valor inválido em: {f}", "Invalid value in: {f}"),
    "min_val": ("{f} deve ser no mínimo {m}", "{f} must be at least {m}"),
    "err_fixpos": ("Capture uma posição fixa primeiro.", "Capture a fixed position first."),
    "err_seq": ("Adicione pelo menos um ponto à sequência.", "Add at least one point to the sequence."),
    "err_sch": ("Horário inválido (use 0-23 e 0-59).", "Invalid time (use 0-23 and 0-59)."),
}

THEMES = {
    "dark": dict(BG="#1e1f26", PANEL="#272936", FIELD="#32354a", FG="#e8e9f0", MUTED="#9a9db3",
                 ACCENT="#4f8cff", GREEN="#2ecc71", RED="#e74c3c", OFF="#3a3d52"),
    "light": dict(BG="#f2f3f7", PANEL="#ffffff", FIELD="#e6e8f0", FG="#1d1e26", MUTED="#5d6075",
                  ACCENT="#2f6fe0", GREEN="#27ae60", RED="#d63a2b", OFF="#c9ccd9"),
}


class AstroClicker(tk.Tk):
    def __init__(self):
        super().__init__()
        self.title("AstroClicker" + (" (build %d)" % BUILD_NUMBER if BUILD_NUMBER else ""))
        self.resizable(False, False)
        self.attributes("-topmost", True)

        self.cfg = self._load_config()
        self.lang = 0 if self.cfg.get("lang", 0) == 0 else 1
        self.theme = "light" if self.cfg.get("theme") == "light" else "dark"

        self.stop_event = threading.Event()
        self.worker = None
        self.click_count = 0
        self.running = False
        self.phase = "idle"
        self.wait_until = 0.0
        self.first_click = 0.0
        self._ui_running = False
        self.fixed_pos = None
        self.seq = []
        self.hotkey = "key:f6"
        self.capturing_key = False
        self._cap_wait = False
        self._hotkey_was_down = False
        self.history = []
        self.upd_ver = 0
        self._upd_shown = False
        self.root = None

        self._rebuild(first=True)
        self.protocol("WM_DELETE_WINDOW", self._on_close)
        self.after(50, self._poll)
        threading.Thread(target=self._check_update, daemon=True).start()

    # ------------------------------------------------------------ config
    def _load_config(self):
        try:
            return json.loads(CONFIG_PATH.read_text(encoding="utf-8"))
        except Exception:
            return {}

    def _save_config(self):
        try:
            CONFIG_PATH.parent.mkdir(parents=True, exist_ok=True)
            CONFIG_PATH.write_text(json.dumps(self.cfg, ensure_ascii=False, indent=1),
                                   encoding="utf-8")
        except Exception:
            pass

    def t(self, key, **kw):
        v = STR[key][self.lang]
        return v.format(**kw) if kw else v

    # ------------------------------------------------------------ estado
    def _get_state(self):
        g = lambda v, d="0": v.get() if v is not None else d
        return {
            "h": g(self.var_h), "m": g(self.var_m), "s": g(self.var_s), "ms": g(self.var_ms, "100"),
            "jit": g(self.var_jitter), "btn": self.cb_button.current(), "type": self.cb_type.current(),
            "repmode": g(self.var_repeat_mode, "inf"), "repn": g(self.var_repeat_n, "100"),
            "posmode": g(self.var_pos_mode, "cursor"), "fixed": self.fixed_pos,
            "hotkey": self.hotkey, "delay": g(self.var_delay), "stopmin": g(self.var_stopmin),
            "sch_use": bool(self.var_sch_use.get()), "sch_h": g(self.var_sch_h, "12"),
            "sch_m": g(self.var_sch_m), "seq_use": bool(self.var_seq_use.get()),
            "seq": [list(p) for p in self.seq],
        }

    def _set_state(self, st):
        d = lambda k, x: st.get(k, x)
        self.var_h.set(str(d("h", "0"))); self.var_m.set(str(d("m", "0")))
        self.var_s.set(str(d("s", "0"))); self.var_ms.set(str(d("ms", "100")))
        self.var_jitter.set(str(d("jit", "0")))
        self.cb_button.current(max(0, min(2, int(d("btn", 0)))))
        self.cb_type.current(max(0, min(1, int(d("type", 0)))))
        self.var_repeat_mode.set(d("repmode", "inf")); self.var_repeat_n.set(str(d("repn", "100")))
        fixed = d("fixed", None)
        self.fixed_pos = tuple(fixed) if fixed else None
        self.var_pos_mode.set("fixed" if (d("posmode", "cursor") == "fixed" and self.fixed_pos) else "cursor")
        self._refresh_pos_label()
        self.hotkey = d("hotkey", "key:f6")
        self.capturing_key = False
        self.btn_hotkey.config(text=spec_label(self.hotkey))
        self.var_delay.set(str(d("delay", "0"))); self.var_stopmin.set(str(d("stopmin", "0")))
        self.var_sch_use.set(1 if d("sch_use", False) else 0)
        self.var_sch_h.set(str(d("sch_h", "12"))); self.var_sch_m.set(str(d("sch_m", "0")))
        self.var_seq_use.set(1 if d("seq_use", False) else 0)
        self.seq = [tuple(p) for p in d("seq", [])][:MAX_SEQ]
        self._refresh_seq()

    def _refresh_pos_label(self):
        if self.fixed_pos:
            self.lbl_pos.config(text="X=%d  Y=%d" % self.fixed_pos)
        else:
            self.lbl_pos.config(text=self.t("undef"))

    def _refresh_seq(self):
        self.lb_seq.delete(0, "end")
        for i, (x, y, d) in enumerate(self.seq):
            self.lb_seq.insert("end", "%d:  X=%d  Y=%d  -  %d ms" % (i + 1, x, y, d))

    def _refresh_hist(self):
        lines = [self.t("last")]
        lines += ["  " + h for h in self.history] if self.history else ["  " + self.t("none")]
        self.lbl_hist.config(text="\n".join(lines))

    # ------------------------------------------------------------ estilo/UI
    def _build_style(self):
        c = THEMES[self.theme]
        self.c = c
        self.configure(bg=c["BG"])
        style = ttk.Style(self)
        style.theme_use("clam")
        style.configure(".", background=c["BG"], foreground=c["FG"], fieldbackground=c["FIELD"])
        style.configure("TFrame", background=c["BG"])
        style.configure("Panel.TFrame", background=c["PANEL"])
        style.configure("TLabel", background=c["PANEL"], foreground=c["FG"], font=("Segoe UI", 10))
        style.configure("Muted.TLabel", background=c["PANEL"], foreground=c["MUTED"], font=("Segoe UI", 9))
        style.configure("Title.TLabel", background=c["BG"], foreground=c["FG"], font=("Segoe UI", 16, "bold"))
        style.configure("Sub.TLabel", background=c["BG"], foreground=c["MUTED"], font=("Segoe UI", 9))
        style.configure("Status.TLabel", background=c["BG"], foreground=c["MUTED"], font=("Segoe UI", 10, "bold"))
        style.configure("TRadiobutton", background=c["PANEL"], foreground=c["FG"], font=("Segoe UI", 10))
        style.map("TRadiobutton", background=[("active", c["PANEL"])])
        style.configure("TCheckbutton", background=c["PANEL"], foreground=c["FG"], font=("Segoe UI", 10))
        style.map("TCheckbutton", background=[("active", c["PANEL"])])
        style.configure("Bg.TCheckbutton", background=c["BG"], foreground=c["FG"], font=("Segoe UI", 9))
        style.configure("TSpinbox", fieldbackground=c["FIELD"], foreground=c["FG"], arrowcolor=c["FG"],
                        bordercolor=c["FIELD"], lightcolor=c["FIELD"], darkcolor=c["FIELD"])
        style.configure("TCombobox", fieldbackground=c["FIELD"], background=c["FIELD"], foreground=c["FG"],
                        arrowcolor=c["FG"], bordercolor=c["FIELD"], lightcolor=c["FIELD"], darkcolor=c["FIELD"])
        style.map("TCombobox", fieldbackground=[("readonly", c["FIELD"])],
                  foreground=[("readonly", c["FG"])])
        style.configure("Start.TButton", background=c["GREEN"], foreground="white",
                        font=("Segoe UI", 11, "bold"), padding=8, borderwidth=0)
        style.map("Start.TButton", background=[("active", c["GREEN"]), ("disabled", c["OFF"])])
        style.configure("Stop.TButton", background=c["RED"], foreground="white",
                        font=("Segoe UI", 11, "bold"), padding=8, borderwidth=0)
        style.map("Stop.TButton", background=[("active", c["RED"]), ("disabled", c["OFF"])])
        style.configure("Small.TButton", background=c["ACCENT"], foreground="white",
                        font=("Segoe UI", 9), padding=4, borderwidth=0)
        style.map("Small.TButton", background=[("active", c["ACCENT"])])
        style.configure("Plain.TButton", background=c["FIELD"], foreground=c["FG"],
                        font=("Segoe UI", 9), padding=4, borderwidth=0)

    def _panel(self, parent, title):
        wrap = ttk.Frame(parent, style="Panel.TFrame", padding=12)
        wrap.pack(fill="x", pady=(0, 10))
        ttk.Label(wrap, text=title, style="Muted.TLabel").grid(
            row=0, column=0, columnspan=8, sticky="w", pady=(0, 6))
        return wrap

    def _rebuild(self, first=False):
        state = None if first else self._get_state()
        if self.root is not None:
            self.root.destroy()
        self._build_style()
        self._build_ui()
        if first:
            last = self.cfg.get("last")
            if last:
                try:
                    self._set_state(last)
                except Exception:
                    pass
            else:
                self._refresh_seq()
        else:
            self._set_state(state)
        self._set_ui_running(self.running)
        self._refresh_hist()
        self._show_update()

    def _build_ui(self):
        self.root = ttk.Frame(self, padding=16)
        self.root.pack(fill="both", expand=True)
        left = ttk.Frame(self.root)
        left.grid(row=0, column=0, sticky="n")
        right = ttk.Frame(self.root)
        right.grid(row=0, column=1, sticky="n", padx=(14, 0))

        ttk.Label(left, text="AstroClicker", style="Title.TLabel").pack(anchor="w")
        ttk.Label(left, text=self.t("subtitle"), style="Sub.TLabel").pack(anchor="w", pady=(0, 12))

        # ---- Intervalo
        p = self._panel(left, self.t("interval"))
        self.var_h = tk.StringVar(value="0")
        self.var_m = tk.StringVar(value="0")
        self.var_s = tk.StringVar(value="0")
        self.var_ms = tk.StringVar(value="100")
        for i, (key, var, mx) in enumerate(
                [("hours", self.var_h, 99), ("min", self.var_m, 59),
                 ("sec", self.var_s, 59), ("ms", self.var_ms, 999)]):
            ttk.Spinbox(p, from_=0, to=mx, width=5, textvariable=var,
                        justify="center").grid(row=1, column=i * 2, padx=(0, 4))
            ttk.Label(p, text=self.t(key), style="Muted.TLabel").grid(
                row=1, column=i * 2 + 1, padx=(0, 10))
        ttk.Label(p, text=self.t("jitter"), style="Muted.TLabel").grid(
            row=2, column=0, columnspan=4, sticky="w", pady=(8, 0))
        self.var_jitter = tk.StringVar(value="0")
        ttk.Spinbox(p, from_=0, to=5000, width=6, textvariable=self.var_jitter,
                    justify="center").grid(row=2, column=4, columnspan=2, pady=(8, 0), sticky="w")

        # ---- Clique
        p = self._panel(left, self.t("click"))
        ttk.Label(p, text=self.t("button")).grid(row=1, column=0, sticky="w")
        self.cb_button = ttk.Combobox(p, values=self.t("buttons"), state="readonly", width=10)
        self.cb_button.current(0)
        self.cb_button.grid(row=1, column=1, padx=(6, 18))
        ttk.Label(p, text=self.t("type")).grid(row=1, column=2, sticky="w")
        self.cb_type = ttk.Combobox(p, values=self.t("types"), state="readonly", width=10)
        self.cb_type.current(0)
        self.cb_type.grid(row=1, column=3, padx=(6, 0))

        # ---- Repeticao
        p = self._panel(left, self.t("repeat_g"))
        self.var_repeat_mode = tk.StringVar(value="inf")
        ttk.Radiobutton(p, text=self.t("until"), variable=self.var_repeat_mode,
                        value="inf").grid(row=1, column=0, columnspan=3, sticky="w")
        ttk.Radiobutton(p, text=self.t("repeat"), variable=self.var_repeat_mode,
                        value="n").grid(row=2, column=0, sticky="w", pady=(4, 0))
        self.var_repeat_n = tk.StringVar(value="100")
        ttk.Spinbox(p, from_=1, to=9999999, width=8, textvariable=self.var_repeat_n,
                    justify="center").grid(row=2, column=1, padx=6, pady=(4, 0))
        ttk.Label(p, text=self.t("times"), style="Muted.TLabel").grid(row=2, column=2, pady=(4, 0))

        # ---- Posicao
        p = self._panel(left, self.t("pos_g"))
        self.var_pos_mode = tk.StringVar(value="cursor")
        ttk.Radiobutton(p, text=self.t("at_mouse"), variable=self.var_pos_mode,
                        value="cursor").grid(row=1, column=0, columnspan=4, sticky="w")
        ttk.Radiobutton(p, text=self.t("fixed"), variable=self.var_pos_mode,
                        value="fixed").grid(row=2, column=0, sticky="w", pady=(4, 0))
        self.lbl_pos = ttk.Label(p, text=self.t("undef"), style="Muted.TLabel")
        self.lbl_pos.grid(row=2, column=1, padx=8, pady=(4, 0))
        ttk.Button(p, text=self.t("capture"), style="Small.TButton",
                   command=self.capture_position).grid(row=2, column=2, pady=(4, 0))

        # ---- Atalho / atraso
        p = self._panel(left, self.t("hot_g"))
        ttk.Label(p, text=self.t("hotkey")).grid(row=1, column=0, sticky="w")
        self.btn_hotkey = ttk.Button(p, text=spec_label(self.hotkey), style="Small.TButton",
                                     width=8, command=self.begin_key_capture)
        self.btn_hotkey.grid(row=1, column=1, padx=(6, 18))
        ttk.Label(p, text=self.t("delay")).grid(row=1, column=2, sticky="w")
        self.var_delay = tk.StringVar(value="0")
        ttk.Spinbox(p, from_=0, to=86400, width=5, textvariable=self.var_delay,
                    justify="center").grid(row=1, column=3, padx=(6, 0))

        # ---- Botoes
        btns = ttk.Frame(left)
        btns.pack(fill="x", pady=(2, 8))
        self.btn_start = ttk.Button(btns, text=self.t("start"), style="Start.TButton", command=self.start)
        self.btn_start.pack(side="left", expand=True, fill="x", padx=(0, 5))
        self.btn_stop = ttk.Button(btns, text=self.t("stop"), style="Stop.TButton",
                                   command=self.stop, state="disabled")
        self.btn_stop.pack(side="left", expand=True, fill="x", padx=(5, 0))

        self.lbl_status = ttk.Label(left, text=self.t("idle", n=self.click_count), style="Status.TLabel")
        self.lbl_status.pack(anchor="w")
        ttk.Label(left, text=self.t("hint"), style="Sub.TLabel").pack(anchor="w", pady=(2, 6))

        row = ttk.Frame(left)
        row.pack(fill="x")
        ttk.Label(row, text=self.t("lang"), style="Sub.TLabel").pack(side="left")
        self.cb_lang = ttk.Combobox(row, values=["Português", "English"], state="readonly", width=10)
        self.cb_lang.current(self.lang)
        self.cb_lang.pack(side="left", padx=(6, 10))
        self.cb_lang.bind("<<ComboboxSelected>>", self._on_lang)
        ttk.Button(row, style="Plain.TButton",
                   text=self.t("theme_dark" if self.theme == "dark" else "theme_light"),
                   command=self._toggle_theme).pack(side="left")
        self.btn_update = ttk.Button(left, style="Small.TButton", command=lambda: webbrowser.open(RELEASES_URL))

        # ===== coluna direita =====
        # ---- Sequencia
        p = self._panel(right, self.t("seq_g"))
        self.var_seq_use = tk.IntVar(value=0)
        ttk.Checkbutton(p, text=self.t("seq_use"), variable=self.var_seq_use).grid(
            row=1, column=0, columnspan=3, sticky="w")
        self.lb_seq = tk.Listbox(p, height=5, width=36, bg=self.c["FIELD"], fg=self.c["FG"],
                                 selectbackground=self.c["ACCENT"], highlightthickness=0, bd=0,
                                 exportselection=False, font=("Segoe UI", 9))
        self.lb_seq.grid(row=2, column=0, columnspan=3, pady=(6, 6), sticky="we")
        self.btn_seq_add = ttk.Button(p, text=self.t("seq_add"), style="Small.TButton",
                                      command=self.add_seq_point)
        self.btn_seq_add.grid(row=3, column=0, sticky="we")
        ttk.Button(p, text=self.t("seq_del"), style="Plain.TButton",
                   command=self.del_seq_point).grid(row=3, column=1, padx=4)
        ttk.Button(p, text=self.t("seq_clr"), style="Plain.TButton",
                   command=self.clear_seq).grid(row=3, column=2)
        ttk.Label(p, text=self.t("seq_hint"), style="Muted.TLabel").grid(
            row=4, column=0, columnspan=3, sticky="w", pady=(6, 0))

        # ---- Perfis
        p = self._panel(right, self.t("prof_g"))
        self.cb_prof = ttk.Combobox(p, values=sorted(self.cfg.get("profiles", {}).keys()), width=34)
        self.cb_prof.grid(row=1, column=0, columnspan=3, sticky="we", pady=(0, 6))
        ttk.Button(p, text=self.t("save"), style="Small.TButton",
                   command=self.save_profile).grid(row=2, column=0, sticky="we")
        ttk.Button(p, text=self.t("load"), style="Small.TButton",
                   command=self.load_profile).grid(row=2, column=1, padx=4, sticky="we")
        ttk.Button(p, text=self.t("delete"), style="Plain.TButton",
                   command=self.delete_profile).grid(row=2, column=2, sticky="we")

        # ---- Parar sozinho / agendar
        p = self._panel(right, self.t("sch_g"))
        ttk.Label(p, text=self.t("stopmin")).grid(row=1, column=0, sticky="w")
        self.var_stopmin = tk.StringVar(value="0")
        ttk.Spinbox(p, from_=0, to=100000, width=6, textvariable=self.var_stopmin,
                    justify="center").grid(row=1, column=1, columnspan=3, padx=(8, 0), sticky="e")
        self.var_sch_use = tk.IntVar(value=0)
        ttk.Checkbutton(p, text=self.t("sched"), variable=self.var_sch_use).grid(
            row=2, column=0, sticky="w", pady=(6, 0))
        self.var_sch_h = tk.StringVar(value="12")
        self.var_sch_m = tk.StringVar(value="0")
        f = ttk.Frame(p, style="Panel.TFrame")
        f.grid(row=2, column=1, columnspan=3, sticky="e", pady=(6, 0))
        ttk.Spinbox(f, from_=0, to=23, width=3, textvariable=self.var_sch_h, justify="center",
                    format="%02.0f").pack(side="left")
        ttk.Label(f, text=":").pack(side="left", padx=2)
        ttk.Spinbox(f, from_=0, to=59, width=3, textvariable=self.var_sch_m, justify="center",
                    format="%02.0f").pack(side="left")

        # ---- Estatisticas
        p = self._panel(right, self.t("stat_g"))
        self.lbl_cps = ttk.Label(p, text=self.t("cps", v=0.0))
        self.lbl_cps.grid(row=1, column=0, sticky="w")
        self.lbl_hist = ttk.Label(p, text="", style="Muted.TLabel", justify="left")
        self.lbl_hist.grid(row=2, column=0, sticky="w", pady=(4, 0))

    # ------------------------------------------------- idioma / tema / update
    def _on_lang(self, _event=None):
        new = self.cb_lang.current()
        if new != self.lang:
            self.lang = new
            self.cfg["lang"] = new
            self._rebuild()

    def _toggle_theme(self):
        self.theme = "light" if self.theme == "dark" else "dark"
        self.cfg["theme"] = self.theme
        self._rebuild()

    def _check_update(self):
        try:
            req = urllib.request.Request(API_URL, headers={"Accept": "application/vnd.github+json",
                                                           "User-Agent": "AstroClicker"})
            with urllib.request.urlopen(req, timeout=8) as r:
                data = r.read(60000).decode("utf-8", "ignore")
            m = re.search(r"AstroClicker build (\d+)", data)
            if m and int(m.group(1)) > BUILD_NUMBER:
                self.upd_ver = int(m.group(1))
        except Exception:
            pass  # sem internet ou repositorio privado: ignora

    def _show_update(self):
        self._upd_shown = self.upd_ver > 0
        if self.upd_ver > 0 and self.btn_update.winfo_exists():
            self.btn_update.config(text=self.t("update", v=self.upd_ver))
            self.btn_update.pack(fill="x", pady=(8, 0))

    # ------------------------------------------------------------- helpers
    def _int(self, var, name, minimum=0):
        try:
            value = int(var.get())
        except ValueError:
            raise ValueError(self.t("invalid", f=name))
        if value < minimum:
            raise ValueError(self.t("min_val", f=name, m=minimum))
        return value

    def _interval_ms(self):
        try:
            h, m, s, ms = (int(v.get()) for v in (self.var_h, self.var_m, self.var_s, self.var_ms))
        except ValueError:
            return 100
        return max(1, ((h * 60 + m) * 60 + s) * 1000 + ms)

    def capture_position(self):
        self._capture_countdown(3, "pos")

    def add_seq_point(self):
        if len(self.seq) < MAX_SEQ:
            self._capture_countdown(3, "seq")

    def _capture_countdown(self, n, mode):
        target = self.lbl_pos if mode == "pos" else self.btn_seq_add
        if not target.winfo_exists():
            return
        if n > 0:
            target.config(text=self.t("poswait", n=n))
            self.after(1000, lambda: self._capture_countdown(n - 1, mode))
            return
        x, y = get_cursor_pos()
        if mode == "pos":
            self.fixed_pos = (x, y)
            self._refresh_pos_label()
            self.var_pos_mode.set("fixed")
        else:
            self.btn_seq_add.config(text=self.t("seq_add"))
            self.seq.append((x, y, self._interval_ms()))
            self._refresh_seq()

    def del_seq_point(self):
        sel = self.lb_seq.curselection()
        if sel:
            del self.seq[sel[0]]
            self._refresh_seq()

    def clear_seq(self):
        self.seq = []
        self._refresh_seq()

    def begin_key_capture(self):
        _capture["key"] = None
        _capture["on"] = True
        self.capturing_key = True
        self._cap_wait = True
        self.btn_hotkey.config(text=self.t("presskey"))

    # -------------------------------------------------------------- perfis
    def _profile_name(self):
        name = self.cb_prof.get().strip()
        if not name:
            messagebox.showwarning("AstroClicker", self.t("prof_name"))
        return name

    def _refresh_profiles(self):
        self.cb_prof["values"] = sorted(self.cfg.get("profiles", {}).keys())

    def save_profile(self):
        name = self._profile_name()
        if name:
            self.cfg.setdefault("profiles", {})[name] = self._get_state()
            self._save_config()
            self._refresh_profiles()

    def load_profile(self):
        name = self._profile_name()
        if name:
            st = self.cfg.get("profiles", {}).get(name)
            if st is None:
                messagebox.showwarning("AstroClicker", self.t("prof_nf"))
            else:
                self._set_state(st)

    def delete_profile(self):
        name = self._profile_name()
        if name:
            self.cfg.get("profiles", {}).pop(name, None)
            self._save_config()
            self._refresh_profiles()
            self.cb_prof.set("")

    # --------------------------------------------------------- controle
    def start(self):
        if self.running:
            return
        try:
            h = self._int(self.var_h, self.t("hours"))
            m = self._int(self.var_m, self.t("min"))
            s = self._int(self.var_s, self.t("sec"))
            ms = self._int(self.var_ms, "ms")
            jitter = self._int(self.var_jitter, self.t("jitter"))
            delay = self._int(self.var_delay, self.t("delay"))
            stopmin = self._int(self.var_stopmin, self.t("stopmin"))
            repeat = None
            if self.var_repeat_mode.get() == "n":
                repeat = self._int(self.var_repeat_n, self.t("repeat"), 1)
            sch_h = sch_m = 0
            if self.var_sch_use.get():
                sch_h = self._int(self.var_sch_h, self.t("sched"))
                sch_m = self._int(self.var_sch_m, self.t("sched"))
                if sch_h > 23 or sch_m > 59:
                    raise ValueError(self.t("err_sch"))
        except ValueError as e:
            messagebox.showerror(self.t("err"), str(e))
            return

        interval = max(0.001, h * 3600 + m * 60 + s + ms / 1000.0)
        use_seq = bool(self.var_seq_use.get())
        if use_seq and not self.seq:
            messagebox.showwarning("AstroClicker", self.t("err_seq"))
            return
        if not use_seq and self.var_pos_mode.get() == "fixed" and self.fixed_pos is None:
            messagebox.showwarning("AstroClicker", self.t("err_fixpos"))
            return

        if self.var_sch_use.get():
            now = time.localtime()
            now_s = now.tm_hour * 3600 + now.tm_min * 60 + now.tm_sec
            diff = sch_h * 3600 + sch_m * 60 - now_s
            if diff <= 0:
                diff += 86400
            delay = diff

        config = {
            "interval": interval,
            "jitter": jitter / 1000.0,
            "button": max(0, self.cb_button.current()),
            "double": self.cb_type.current() == 1,
            "repeat": repeat,
            "pos": self.fixed_pos if self.var_pos_mode.get() == "fixed" else None,
            "delay": delay,
            "stop_after": stopmin * 60,
            "seq": list(self.seq) if use_seq else None,
        }

        self.stop_event.clear()
        self.click_count = 0
        self.running = True
        self.phase = "wait"
        self._set_ui_running(True)
        self.worker = threading.Thread(target=self._run, args=(config,), daemon=True)
        self.worker.start()

    def stop(self):
        self.stop_event.set()

    def _run(self, cfg):
        try:
            self.wait_until = time.monotonic() + cfg["delay"]
            if cfg["delay"] > 0 and self.stop_event.wait(cfg["delay"]):
                return
            self.phase = "run"
            t0 = self.first_click = time.monotonic()
            done = 0
            idx = 0
            seq = cfg["seq"]
            while not self.stop_event.is_set():
                if get_cursor_pos() == (0, 0):  # canto = parada de emergencia
                    break
                if cfg["stop_after"] and time.monotonic() - t0 >= cfg["stop_after"]:
                    break
                if seq:
                    x, y, d = seq[idx]
                    idx = (idx + 1) % len(seq)
                    set_cursor_pos(x, y)
                    wait = d / 1000.0
                else:
                    if cfg["pos"] is not None:
                        set_cursor_pos(*cfg["pos"])
                    wait = cfg["interval"]
                mouse_click(cfg["button"])
                if cfg["double"]:
                    time.sleep(0.03)
                    mouse_click(cfg["button"])
                done += 1
                self.click_count = done
                if cfg["repeat"] is not None and done >= cfg["repeat"]:
                    break
                if cfg["jitter"] > 0:
                    wait = max(0.001, wait + random.uniform(-cfg["jitter"], cfg["jitter"]))
                if cfg["stop_after"]:
                    left = cfg["stop_after"] - (time.monotonic() - t0)
                    if left <= 0:
                        break
                    wait = min(wait, left)
                if self.stop_event.wait(wait):
                    break
        finally:
            self.running = False

    # ------------------------------------------------------ loop da interface
    def _poll(self):
        if self.capturing_key:
            if self._cap_wait:
                if not _pressed:
                    self._cap_wait = False
            elif _capture["key"] is not None:
                if _capture["key"] != "key:esc":
                    self.hotkey = _capture["key"]
                _capture["on"] = False
                self.capturing_key = False
                self._hotkey_was_down = True
                self.btn_hotkey.config(text=spec_label(self.hotkey))
        else:
            down = key_is_down(self.hotkey)
            if down and not self._hotkey_was_down:
                if self.running:
                    self.stop()
                else:
                    self.start()
            self._hotkey_was_down = down

        running = self.running
        if running != self._ui_running:
            if not running and self.click_count > 0:
                secs = int(time.monotonic() - self.first_click)
                cps = self.click_count / secs if secs > 0 else float(self.click_count)
                self.history.insert(0, self.t("session", n=self.click_count, s=secs, c=cps))
                self.history = self.history[:3]
                self._refresh_hist()
            self._set_ui_running(running)

        if running and self.phase == "wait":
            left = max(0, int(self.wait_until - time.monotonic() + 0.999))
            self.lbl_status.config(text=self.t("wait", n=left), foreground=self.c["ACCENT"])
        elif running:
            self.lbl_status.config(text=self.t("run", n=self.click_count), foreground=self.c["GREEN"])
        else:
            self.lbl_status.config(text=self.t("idle", n=self.click_count), foreground=self.c["MUTED"])

        if running and self.phase == "run":
            el = time.monotonic() - self.first_click
            cps = self.click_count / el if el > 0 else 0.0
        else:
            cps = 0.0
        self.lbl_cps.config(text=self.t("cps", v=cps))
        if self.upd_ver and not self._upd_shown:
            self._upd_shown = True
            self._show_update()
        self.after(30, self._poll)

    def _set_ui_running(self, running):
        self._ui_running = running
        if running:
            self.btn_start.state(["disabled"])
            self.btn_stop.state(["!disabled"])
        else:
            self.btn_start.state(["!disabled"])
            self.btn_stop.state(["disabled"])

    def _on_close(self):
        try:
            self.cfg["last"] = self._get_state()
            self.cfg["lang"] = self.lang
            self.cfg["theme"] = self.theme
            self._save_config()
        finally:
            self.stop()
            self.destroy()


if __name__ == "__main__":
    AstroClicker().mainloop()
