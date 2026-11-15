import random
import tkinter as tk
from tkinter import messagebox, ttk

# Sayfalar için görsel renk ve ikon paleti
PAGE_COLORS = {
    0: ("#FF5733", "P-0"),
    1: ("#33FF57", "P-1"),
    2: ("#3357FF", "P-2"),
    3: ("#F3FF33", "P-3"),
    4: ("#FF33F3", "P-4"),
    5: ("#33FFF0", "P-5"),
    6: ("#FFA533", "P-6"),
    7: ("#A533FF", "P-7"),
    8: ("#33FFA5", "P-8"),
    9: ("#FF3366", "P-9"),
}


def get_page_style(page_num):
  if page_num in PAGE_COLORS:
    return PAGE_COLORS[page_num]
  else:
    random.seed(page_num)
    color = f"#{random.randint(100, 255):02x}{random.randint(100, 255):02x}{random.randint(100, 255):02x}"
    return (color, f"P-{page_num}")


def run_simulation_logic(refs, num_frames):
  total_requests = len(refs)

  # FIFO
  fifo_frames = [-1] * num_frames
  fifo_next = 0
  fifo_steps = []
  fifo_faults = fifo_hits = 0

  # LRU
  lru_frames = [-1] * num_frames
  lru_times = [-1] * num_frames
  lru_steps = []
  lru_faults = 0
  lru_hits = 0

  # Optimal
  opt_frames = [-1] * num_frames
  opt_arrival = [-1] * num_frames
  opt_steps = []
  opt_faults = 0
  opt_hits = 0

  for step_idx, page in enumerate(refs):
    # --- FIFO ---
    f_hit = page in fifo_frames
    f_rep = -1
    if f_hit:
      fifo_hits += 1
    else:
      fifo_faults += 1
      if -1 in fifo_frames:
        fifo_frames[fifo_frames.index(-1)] = page
      else:
        f_rep = fifo_frames[fifo_next]
        fifo_frames[fifo_next] = page
        fifo_next = (fifo_next + 1) % num_frames
    fifo_steps.append({
        "step": step_idx + 1,
        "page": page,
        "frames": list(fifo_frames),
        "is_hit": f_hit,
        "replaced": f_rep,
    })

    # --- LRU ---
    l_hit = page in lru_frames
    l_rep = -1
    if l_hit:
      lru_hits += 1
      idx = lru_frames.index(page)
      lru_times[idx] = step_idx
    else:
      lru_faults += 1
      if -1 in lru_frames:
        idx = lru_frames.index(-1)
        lru_frames[idx] = page
        lru_times[idx] = step_idx
      else:
        lru_idx = lru_times.index(min(lru_times))
        l_rep = lru_frames[lru_idx]
        lru_frames[lru_idx] = page
        lru_times[lru_idx] = step_idx
    lru_steps.append({
        "step": step_idx + 1,
        "page": page,
        "frames": list(lru_frames),
        "is_hit": l_hit,
        "replaced": l_rep,
    })

    # --- Optimal ---
    o_hit = page in opt_frames
    o_rep = -1
    if o_hit:
      opt_hits += 1
    else:
      opt_faults += 1
      if -1 in opt_frames:
        idx = opt_frames.index(-1)
        opt_frames[idx] = page
        opt_arrival[idx] = step_idx
      else:
        victim_idx = -1
        farthest_use = -1
        for i in range(num_frames):
          next_use = float("inf")
          for future in range(step_idx + 1, len(refs)):
            if refs[future] == opt_frames[i]:
              next_use = future
              break
          if next_use > farthest_use:
            farthest_use = next_use
            victim_idx = i
          elif next_use == farthest_use:
            if opt_arrival[i] < opt_arrival[victim_idx]:
              victim_idx = i
        o_rep = opt_frames[victim_idx]
        opt_frames[victim_idx] = page
        opt_arrival[victim_idx] = step_idx
    opt_steps.append({
        "step": step_idx + 1,
        "page": page,
        "frames": list(opt_frames),
        "is_hit": o_hit,
        "replaced": o_rep,
    })

  return {
      "FIFO": {
          "name": "FIFO (First-In, First-Out)",
          "steps": fifo_steps,
          "faults": fifo_faults,
          "hits": fifo_hits,
      },
      "LRU": {
          "name": "LRU (Least Recently Used)",
          "steps": lru_steps,
          "faults": lru_faults,
          "hits": lru_hits,
      },
      "OPT": {
          "name": "Optimal (OPT)",
          "steps": opt_steps,
          "faults": opt_faults,
          "hits": opt_hits,
      },
      "total": total_requests,
  }


class DetailedAlgorithmWindow:
  """Her bir algoritma için açılan ayrı detay inceleme penceresi"""

  def __init__(self, parent, algo_key, algo_data, num_frames, total_refs):
    self.win = tk.Toplevel(parent)
    self.win.title(f"Detaylı İnceleme: {algo_data['name']}")
    self.win.geometry("700x550")
    self.win.minsize(600, 450)

    self.algo_data = algo_data
    self.num_frames = num_frames
    self.total_refs = total_refs
    self.current_step = 0

    # Üst Bilgi Kartı
    header_frame = ttk.LabelFrame(
        self.win, text=f" {algo_data['name']} Performans Özeti ", padding=10
    )
    header_frame.pack(fill="x", padx=10, pady=10)

    fault_rate = (
        (algo_data["faults"] / total_refs) * 100 if total_refs > 0 else 0
    )
    info_text = (
        f"Toplam İstek: {total_refs}  |  İsabet (Hit): {algo_data['hits']}  |"
        f"  Hata (Fault): {algo_data['faults']}  |  Hata Oranı:"
        f" {fault_rate:.2f}%"
    )
    ttk.Label(
        header_frame, text=info_text, font=("Arial", 10, "bold"), foreground="blue"
    ).pack()

    # Kontrol Butonları
    ctrl_frame = ttk.Frame(self.win, padding=5)
    ctrl_frame.pack(fill="x", padx=10)

    self.step_btn = ttk.Button(
        ctrl_frame, text="Sonraki Adım ▶", command=self.next_step
    )
    self.step_btn.pack(side="left", padx=5)

    ttk.Button(
        ctrl_frame, text="Başa Sar ↺", command=self.reset_steps
    ).pack(side="left", padx=5)

    self.step_lbl = ttk.Label(
        ctrl_frame, text="Adım: 0 / 0", font=("Arial", 10, "bold")
    )
    self.step_lbl.pack(side="right", padx=5)

    # Görsel Çerçeve Gösterimi
    vis_frame = ttk.LabelFrame(
        self.win, text=" Anlık RAM Çerçeve Durumu ", padding=15
    )
    vis_frame.pack(fill="x", padx=10, pady=10)

    self.slots_container = ttk.Frame(vis_frame)
    self.slots_container.pack()

    self.slot_labels = []
    for i in range(num_frames):
      lbl = tk.Label(
          self.slots_container,
          text=f"Çerçeve {i+1}\n[ Boş ]",
          font=("Arial", 10, "bold"),
          bg="#e0e0e0",
          fg="#333333",
          width=14,
          height=3,
          relief="raised",
          bd=2,
      )
      lbl.pack(side="left", padx=5)
      self.slot_labels.append(lbl)

    self.status_lbl = ttk.Label(
        vis_frame,
        text="Durum: Başlamadı",
        font=("Consolas", 11, "bold"),
        padding=5,
    )
    self.status_lbl.pack(pady=5)

    # Adım Geçmişi Tablosu (Treeview)
    table_frame = ttk.LabelFrame(
        self.win, text=" Tüm Adım Geçmişi Dökümü ", padding=10
    )
    table_frame.pack(fill="both", expand=True, padx=10, pady=10)

    columns = ["step", "page", "result", "frames"]
    self.tree = ttk.Treeview(
        table_frame, columns=columns, show="headings", height=8
    )
    self.tree.heading("step", text="Adım")
    self.tree.heading("page", text="Talep")
    self.tree.heading("result", text="Sonuç")
    self.tree.heading("frames", text="Çerçeve İçerikleri")

    self.tree.column("step", width=60, anchor="center")
    self.tree.column("page", width=60, anchor="center")
    self.tree.column("result", width=80, anchor="center")
    self.tree.column("frames", width=300, anchor="w")

    scrollbar = ttk.Scrollbar(
        table_frame, orient="vertical", command=self.tree.yview
    )
    self.tree.configure(yscrollcommand=scrollbar.set)
    scrollbar.pack(side="right", fill="y")
    self.tree.pack(side="left", fill="both", expand=True)

    # Tabloyu doldur
    for s in algo_data["steps"]:
      res_str = "HİT" if s["is_hit"] else "FAULT"
      frame_str = ", ".join([str(f) if f != -1 else "-" for f in s["frames"]])
      self.tree.insert(
          "",
          "end",
          values=(
              s["step"],
              s["page"],
              res_str,
              f"[{frame_str}]",
          ),
      )

    self.update_view()

  def next_step(self):
    if self.current_step < len(self.algo_data["steps"]):
      self.current_step += 1
      self.update_view()

  def reset_steps(self):
    self.current_step = 0
    self.update_view()

  def update_view(self):
    total = len(self.algo_data["steps"])
    self.step_lbl.config(text=f"Adım: {self.current_step} / {total}")

    if self.current_step == 0:
      self.status_lbl.config(
          text="Durum: Başlangıç (Henüz istek yapılmadı)", foreground="black"
      )
      for lbl in self.slot_labels:
        lbl.config(text="[ Boş ]", bg="#e0e0e0", fg="#555555")
      return

    s_info = self.algo_data["steps"][self.current_step - 1]
    page = s_info["page"]
    is_hit = s_info["is_hit"]
    frames = s_info["frames"]
    replaced = s_info["replaced"]

    if is_hit:
      self.status_lbl.config(
          text=(
              f"Adım {self.current_step} -> Sayfa {page} İSTENDİ : HİT (Zaten"
              " RAM'de var)"
          ),
          foreground="green",
      )
    else:
      if replaced == -1:
        self.status_lbl.config(
            text=(
                f"Adım {self.current_step} -> Sayfa {page} İSTENDİ : FAULT (Boş"
                " çerçeveye yerleşti)"
            ),
            foreground="#d9822b",
        )
      else:
        self.status_lbl.config(
            text=(
                f"Adım {self.current_step} -> Sayfa {page} İSTENDİ : FAULT"
                f" (Kurban Sayfa: {replaced} atıldı)"
            ),
            foreground="red",
        )

    for i, f_val in enumerate(frames):
      lbl = self.slot_labels[i]
      if f_val == -1:
        lbl.config(text=f"Çerçeve {i+1}\n[ Boş ]", bg="#e0e0e0", fg="#555555")
      else:
        bg_col, p_txt = get_page_style(f_val)
        lbl.config(
            text=f"Çerçeve {i+1}\n⭐ {p_txt}", bg=bg_col, fg="black", relief="raised"
        )


class MainApp:

  def __init__(self, root):
    self.root = root
    self.root.title("OS Sayfa Değiştirme Simülatörü - Ana Kontrol Paneli")
    self.root.geometry("900x700")
    self.root.minsize(800, 600)

    self.sim_data = None
    self.current_step = 0
    self.num_frames = 3

    # 1. Ayar Paneli
    input_frame = ttk.LabelFrame(
        root, text=" Simülasyon Genel Ayarları ", padding=10
    )
    input_frame.pack(fill="x", padx=15, pady=10)

    ttk.Label(input_frame, text="Referans Dizisi:").grid(
        row=0, column=0, sticky="w", pady=2
    )
    self.ref_entry = ttk.Entry(input_frame, width=45)
    self.ref_entry.grid(row=0, column=1, padx=5, pady=2)
    self.ref_entry.insert(0, "7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2")

    ttk.Label(input_frame, text="Çerçeve Sayısı:").grid(
        row=0, column=2, sticky="w", padx=10, pady=2
    )
    self.frame_entry = ttk.Entry(input_frame, width=8)
    self.frame_entry.grid(row=0, column=3, padx=5, pady=2)
    self.frame_entry.insert(0, "3")

    ttk.Button(
        input_frame, text="Simülasyonu Başlat", command=self.init_simulation
    ).grid(row=0, column=4, padx=10, pady=2)

    # 2. Ana Kontrol Çubuğu
    ctrl_frame = ttk.LabelFrame(
        root, text=" Canlı İlerleme Kontrolü ", padding=10
    )
    ctrl_frame.pack(fill="x", padx=15, pady=5)

    self.step_btn = ttk.Button(
        ctrl_frame,
        text="Sonraki Adım [SPACE / TAB]",
        command=self.next_step,
        state="disabled",
    )
    self.step_btn.pack(side="left", padx=5)

    ttk.Button(
        ctrl_frame, text="Başa Sar", command=self.reset_sim
    ).pack(side="left", padx=5)
    ttk.Button(
        ctrl_frame,
        text="Genel İstatistik Raporu",
        command=self.show_general_report,
    ).pack(side="left", padx=5)

    self.incoming_lbl = ttk.Label(
        ctrl_frame,
        text="Gelen İstek: -",
        font=("Arial", 11, "bold"),
        foreground="blue",
    )
    self.incoming_lbl.pack(side="left", padx=15)

    self.progress_lbl = ttk.Label(
        ctrl_frame, text="Adım: 0 / 0", font=("Arial", 10, "bold")
    )
    self.progress_lbl.pack(side="right", padx=10)

    self.root.bind("<space>", lambda e: self.next_step())
    self.root.bind("<Tab>", lambda e: self.next_step())

    # 3. 3 Algoritmanın Aynı Anda Görüleceği Alan
    display_frame = ttk.Frame(root)
    display_frame.pack(fill="both", expand=True, padx=15, pady=10)

    self.algo_widgets = {}
    algo_configs = [
        ("FIFO", "FIFO Algoritması (First-In, First-Out)"),
        ("LRU", "LRU Algoritması (Least Recently Used)"),
        ("OPT", "Optimal Algoritma (OPT)"),
    ]

    for key, title in algo_configs:
      f = ttk.LabelFrame(display_frame, text=f" {title} ", padding=10)
      f.pack(fill="both", expand=True, pady=5)

      top_p = ttk.Frame(f)
      top_p.pack(fill="x", pady=2)

      status_l = ttk.Label(
          top_p, text="Durum: Bekleniyor", font=("Consolas", 10, "bold")
      )
      status_l.pack(side="left")

      # Yan Tarafındaki "Detaylı İncele" Tuşu
      detail_btn = ttk.Button(
          top_p,
          text="🔍 Detaylı İncele (Ayrı Sekme)",
          command=lambda k=key: self.open_detail_window(k),
          state="disabled",
      )
      detail_btn.pack(side="right")

      slots_p = ttk.Frame(f, padding=5)
      slots_p.pack(anchor="w", pady=5)

      self.algo_widgets[key] = {
          "status": status_l,
          "detail_btn": detail_btn,
          "container": slots_p,
          "labels": [],
      }

  def init_simulation(self):
    try:
      refs = [int(x) for x in self.ref_entry.get().replace(",", " ").split()]
      if not refs:
        raise ValueError
    except ValueError:
      messagebox.showerror("Hata", "Lütfen geçerli bir referans dizisi girin!")
      return

    try:
      self.num_frames = int(self.frame_entry.get())
      if self.num_frames <= 0 or self.num_frames > 10:
        raise ValueError
    except ValueError:
      messagebox.showerror("Hata", "Çerçeve sayısı 1 ile 10 arasında olmalıdır.")
      return

    self.sim_data = run_simulation_logic(refs, self.num_frames)
    self.current_step = 0
    self.step_btn.config(state="normal")

    for key in ["FIFO", "LRU", "OPT"]:
      self.algo_widgets[key]["detail_btn"].config(state="normal")
      cont = self.algo_widgets[key]["container"]
      for w in cont.winfo_children():
        w.destroy()

      self.algo_widgets[key]["labels"] = []
      for i in range(self.num_frames):
        lbl = tk.Label(
            cont,
            text=f"Çerçeve {i+1}\n[ Boş ]",
            font=("Arial", 10, "bold"),
            bg="#e0e0e0",
            fg="#333333",
            width=12,
            height=3,
            relief="raised",
            bd=2,
        )
        lbl.pack(side="left", padx=4)
        self.algo_widgets[key]["labels"].append(lbl)

    self.update_main_display()

  def next_step(self):
    if not self.sim_data:
      return
    total = len(self.sim_data["FIFO"]["steps"])
    if self.current_step < total:
      self.current_step += 1
      self.update_main_display()
      if self.current_step == total:
        self.show_general_report()

  def reset_sim(self):
    self.current_step = 0
    if self.sim_data:
      self.update_main_display()

  def update_main_display(self):
    if not self.sim_data or self.current_step == 0:
      self.progress_lbl.config(
          text=f"Adım: 0 / {len(self.sim_data['FIFO']['steps']) if self.sim_data else 0}"
      )
      self.incoming_lbl.config(text="Gelen İstek: -")
      for key in ["FIFO", "LRU", "OPT"]:
        self.algo_widgets[key]["status"].config(
            text="Durum: Başlangıç", foreground="black"
        )
        for lbl in self.algo_widgets[key]["labels"]:
          lbl.config(text="[ Boş ]", bg="#e0e0e0", fg="#333333")
      return

    idx = self.current_step - 1
    total = len(self.sim_data["FIFO"]["steps"])
    self.progress_lbl.config(text=f"Adım: {self.current_step} / {total}")

    curr_page = self.sim_data["FIFO"]["steps"][idx]["page"]
    self.incoming_lbl.config(text=f"Gelen İstek: Sayfa {curr_page}")

    for key in ["FIFO", "LRU", "OPT"]:
      step_info = self.sim_data[key]["steps"][idx]
      is_hit = step_info["is_hit"]
      replaced = step_info["replaced"]
      frames = step_info["frames"]

      if is_hit:
        st_txt, col = "HİT (İsabet)", "green"
      else:
        st_txt, col = (
            ("FAULT (Boş)")
            if replaced == -1
            else f"FAULT (Kurban: {replaced})"
        ), "red"

      self.algo_widgets[key]["status"].config(
          text=f"Durum: {st_txt}", foreground=col
      )

      for i, f_val in enumerate(frames):
        lbl = self.algo_widgets[key]["labels"][i]
        if f_val == -1:
          lbl.config(text=f"Çerçeve {i+1}\n[ Boş ]", bg="#e0e0e0", fg="#555555")
        else:
          bg_c, p_t = get_page_style(f_val)
          lbl.config(
              text=f"Çerçeve {i+1}\n⭐ {p_t}",
              bg=bg_c,
              fg="black",
              relief="raised",
          )

  def open_detail_window(self, algo_key):
    if not self.sim_data:
      return
    DetailedAlgorithmWindow(
        self.root,
        algo_key,
        self.sim_data[algo_key],
        self.num_frames,
        self.sim_data["total"],
    )

  def show_general_report(self):
    if not self.sim_data:
      return
    rep_win = tk.Toplevel(self.root)
    rep_win.title("Genel Karşılaştırma Raporu")
    rep_win.geometry("550x350")

    ttk.Label(
        rep_win,
        text="ALGORİTMA PERFORMANS KARŞILAŞTIRMASI",
        font=("Arial", 11, "bold"),
    ).pack(pady=10)

    txt = tk.Text(
        rep_win, wrap="none", font=("Consolas", 10), padx=10, pady=10
    )
    txt.pack(fill="both", expand=True, padx=10, pady=5)

    tot = self.sim_data["total"]
    results = [
        self.sim_data["FIFO"],
        self.sim_data["LRU"],
        self.sim_data["OPT"],
    ]
    min_f = min(r["faults"] for r in results)

    content = "=" * 55 + "\n"
    content += (
        f"{'Algoritma':<25} | {'Fault':<8} | {'Hit':<8} | {'Hata Oranı'}\n"
    )
    content += "=" * 55 + "\n"

    for r in results:
      rate = (r["faults"] / tot) * 100 if tot > 0 else 0
      tag = " [EN İYİ]" if r["faults"] == min_f else ""
      content += (
          f"{r['name']:<25} | {r['faults']:<8} | {r['hits']:<8} |"
          f" {rate:.2f}%{tag}\n"
      )

    content += "=" * 55 + "\n\n"
    best_names = [r["name"] for r in results if r["faults"] == min_f]
    content += f"🏆 En Başarılı: {', '.join(best_names)}"

    txt.insert("end", content)
    txt.config(state="disabled")


if __name__ == "__main__":
  root = tk.Tk()
  app = MainApp(root)
  root.mainloop()