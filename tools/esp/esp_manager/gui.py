"""
Desktop GUI for esp_manager, built on Tkinter (ships with Python on both
Windows and Linux — on some Linux distros install the `python3-tk` system
package if it's missing).

esptool calls run in a background thread so the window doesn't freeze; a
queue pipes streamed output back to the Tkinter main thread, which is the
only thread allowed to touch widgets.
"""
import queue
import threading
import time
import tkinter as tk
from pathlib import Path
from tkinter import filedialog, messagebox, ttk

from . import core

LOG_DIR = Path(__file__).parent / "logs"


class EspManagerApp:
    def __init__(self, root):
        self.root = root
        root.title("ESP Manager")
        root.geometry("760x600")
        root.minsize(680, 520)

        self.log_queue = queue.Queue()
        self.log_file = None
        self.worker_running = False
        self.monitor_active = False
        self.monitor_stop_event = None

        self._build_widgets()
        self.refresh_ports()
        self.root.after(100, self._poll_log_queue)
        self._on_auto_refresh_toggle()

    # ---------- UI ----------
    def _build_widgets(self):
        top = ttk.Frame(self.root, padding=8)
        top.pack(fill="x")

        ttk.Label(top, text="Port:").pack(side="left")
        self.port_var = tk.StringVar()
        self.port_combo = ttk.Combobox(top, textvariable=self.port_var, width=40, state="readonly")
        self.port_combo.pack(side="left", padx=4)
        ttk.Button(top, text="Refresh", command=self.refresh_ports).pack(side="left")

        # Auto-refresh polls list_ports() every couple seconds so newly
        # plugged-in boards show up without touching the manual button above.
        self.auto_refresh_var = tk.BooleanVar(value=True)
        ttk.Checkbutton(
            top, text="Auto-refresh", variable=self.auto_refresh_var, command=self._on_auto_refresh_toggle
        ).pack(side="left", padx=(12, 0))

        info = ttk.LabelFrame(self.root, text="Board Info", padding=8)
        info.pack(fill="x", padx=8, pady=4)
        info.columnconfigure(1, weight=1)
        self.info_labels = {}
        for i, key in enumerate(["chip_type", "features", "crystal", "usb_mode", "mac", "flash_size"]):
            ttk.Label(info, text=key + ":").grid(row=i, column=0, sticky="w", pady=1)
            # A read-only Entry (not a Label) so the value can be selected and
            # copied with the mouse/keyboard, same as any normal text field.
            val = ttk.Entry(info)
            val.insert(0, "-")
            val.configure(state="readonly")
            val.grid(row=i, column=1, sticky="ew", padx=6, pady=1)
            self.info_labels[key] = val

        # Three button groups side by side as columns in one row.
        groups_row = ttk.Frame(self.root)
        groups_row.pack(fill="x", padx=8, pady=(0, 4))
        groups_row.columnconfigure((0, 1, 2), weight=1, uniform="group")

        # Board operations: the esptool-based actions that need exclusive
        # access to the port (only one may run at a time, and none of these
        # can run while the monitor is active).
        ops = ttk.LabelFrame(groups_row, text="Board Operations", padding=8)
        ops.grid(row=0, column=0, sticky="nsew", padx=(0, 4))
        self.buttons = []
        for text, cmd in [
            ("Identify", self.on_identify),
            ("Read Flash...", self.on_read),
            ("Write Flash...", self.on_write),
            ("Erase Flash", self.on_erase),
        ]:
            b = ttk.Button(ops, text=text, command=cmd)
            b.pack(side="top", fill="x", pady=2)
            self.buttons.append(b)

        # Flash mode only affects Write Flash, so it lives in this group,
        # but note it's not a per-button setting -- Write Flash is just the
        # only one of these four that reads it.
        flash_mode_row = ttk.Frame(ops)
        flash_mode_row.pack(side="top", fill="x", pady=(8, 0))
        ttk.Label(flash_mode_row, text="Flash Mode:").pack(side="left")
        self.flash_mode_var = tk.StringVar(value="keep")
        ttk.Combobox(
            flash_mode_row, textvariable=self.flash_mode_var, width=8, state="readonly",
            values=["keep", "qio", "qout", "dio", "dout"],
        ).pack(side="left", padx=4)
        ttk.Label(ops, text="(Write Flash only)", foreground="gray").pack(side="top", anchor="w")

        # Monitor & info: things that either don't touch the port at all
        # (Device Info) or are safe to toggle independently of the ops above.
        watch = ttk.LabelFrame(groups_row, text="Monitor & Info", padding=8)
        watch.grid(row=0, column=1, sticky="nsew", padx=4)
        self.monitor_button = ttk.Button(watch, text="Start Monitor", command=self.on_monitor_toggle)
        self.monitor_button.pack(side="top", fill="x", pady=2)
        ttk.Button(watch, text="Device Info", command=self.on_device_info).pack(side="top", fill="x", pady=2)

        # Baud lives here since Monitor is where getting it wrong is most
        # obvious (garbled text), but it's also used by every button in
        # Board Operations, not just the monitor.
        baud_row = ttk.Frame(watch)
        baud_row.pack(side="top", fill="x", pady=(8, 0))
        ttk.Label(baud_row, text="Baud:").pack(side="left")
        self.baud_var = tk.StringVar(value="Default")
        ttk.Combobox(
            baud_row, textvariable=self.baud_var, width=10, state="readonly",
            # 74880 is the ESP8266 ROM bootloader's own (non-standard) boot-log
            # baud rate -- included since this repo also manages ESP8266 boards.
            values=["Default", "9600", "57600", "74880", "115200", "230400", "460800", "921600"],
        ).pack(side="left", padx=4)
        ttk.Label(watch, text="(also used by Board Operations)", foreground="gray").pack(side="top", anchor="w")

        # Log tools: operate purely on what's already on screen, no board access.
        logtools = ttk.LabelFrame(groups_row, text="Log Tools", padding=8)
        logtools.grid(row=0, column=2, sticky="nsew", padx=(4, 0))
        ttk.Button(logtools, text="Export Log...", command=self.on_export_log).pack(side="top", fill="x", pady=2)
        ttk.Button(logtools, text="Save Board Info...", command=self.on_save_board_info).pack(
            side="top", fill="x", pady=2
        )
        ttk.Button(logtools, text="Clear Log", command=self.on_clear_log).pack(side="top", fill="x", pady=2)

        log_frame = ttk.LabelFrame(self.root, text="Log", padding=4)
        log_frame.pack(fill="both", expand=True, padx=8, pady=4)
        self.log_text = tk.Text(log_frame, wrap="none", state="disabled", height=16)
        self.log_text.pack(fill="both", expand=True, side="left")
        scroll = ttk.Scrollbar(log_frame, command=self.log_text.yview)
        scroll.pack(side="right", fill="y")
        self.log_text.configure(yscrollcommand=scroll.set)

        self.status_var = tk.StringVar(value="Ready")
        ttk.Label(self.root, textvariable=self.status_var, anchor="w", relief="sunken").pack(fill="x")

    # ---------- Board info helpers (readonly Entry widgets, not Labels, so
    # values can be selected/copied) ----------
    def _set_info_value(self, key, value):
        entry = self.info_labels[key]
        entry.configure(state="normal")
        entry.delete(0, "end")
        entry.insert(0, value)
        entry.configure(state="readonly")

    def _get_info_value(self, key):
        return self.info_labels[key].get()

    # ---------- Port handling ----------
    def refresh_ports(self):
        ports = core.list_ports()
        values = [f"{d} ({desc})" for d, desc in ports]
        self.port_combo["values"] = values
        self._port_devices = [d for d, _ in ports]
        if values and not self.port_var.get():
            self.port_combo.current(0)

    def _on_auto_refresh_toggle(self):
        if getattr(self, "_auto_refresh_job", None) is not None:
            self.root.after_cancel(self._auto_refresh_job)
            self._auto_refresh_job = None
        if self.auto_refresh_var.get():
            self._auto_refresh_tick()

    def _auto_refresh_tick(self):
        self.refresh_ports()
        self._auto_refresh_job = self.root.after(2000, self._auto_refresh_tick)

    def selected_baud(self):
        """Returns None for "Default" (let esptool pick its own speed), else int."""
        value = self.baud_var.get()
        return None if value == "Default" else int(value)

    def selected_flash_mode(self):
        return self.flash_mode_var.get()

    def selected_port(self):
        idx = self.port_combo.current()
        if idx < 0 or idx >= len(self._port_devices):
            messagebox.showwarning("No port selected", "Select a serial port first.")
            return None
        return self._port_devices[idx]

    # ---------- Logging ----------
    def _open_log(self, action):
        LOG_DIR.mkdir(parents=True, exist_ok=True)
        name = f"{time.strftime('%Y%m%d')}_esp_manager_gui_{action}.log"
        return open(LOG_DIR / name, "a", buffering=1, encoding="utf-8")

    def _log_line(self, line):
        self.log_queue.put(line)

    def _poll_log_queue(self):
        try:
            while True:
                line = self.log_queue.get_nowait()
                self.log_text.configure(state="normal")
                self.log_text.insert("end", line)
                self.log_text.see("end")
                self.log_text.configure(state="disabled")
        except queue.Empty:
            pass
        self.root.after(100, self._poll_log_queue)

    # ---------- Background task runner ----------
    def _run_task(self, action, target, on_done):
        if self.worker_running:
            messagebox.showinfo("Busy", "Another operation is already running.")
            return
        if self.monitor_active:
            messagebox.showinfo("Busy", "Stop the serial monitor first — only one operation can use the port at a time.")
            return
        port = self.selected_port()
        if not port:
            return
        self.worker_running = True
        self.status_var.set(f"{action} in progress...")
        for b in self.buttons:
            b.state(["disabled"])
        self.monitor_button.state(["disabled"])

        log_file = self._open_log(action.lower().replace(" ", "_"))

        def callback(line):
            self._log_line(line)
            log_file.write(line)

        def worker():
            try:
                result = target(port, callback)
            except Exception as e:
                result = (False, str(e))
            finally:
                log_file.close()
            self.root.after(0, lambda: self._task_finished(action, result, on_done))

        threading.Thread(target=worker, daemon=True).start()

    def _task_finished(self, action, result, on_done):
        self.worker_running = False
        for b in self.buttons:
            b.state(["!disabled"])
        self.monitor_button.state(["!disabled"])
        ok = result[0] if isinstance(result, tuple) else result.get("success", False)
        self.status_var.set(f"{action}: {'done' if ok else 'FAILED'}")
        if on_done:
            on_done(result)
        if not ok:
            messagebox.showerror(action, f"{action} failed. See log for details.")

    # ---------- Actions ----------
    def on_identify(self):
        def target(port, callback):
            return core.identify(port, baud=self.selected_baud(), log_callback=callback)

        def done(info):
            for key in self.info_labels:
                self._set_info_value(key, info.get(key, "-"))

        self._run_task("Identify", target, done)

    def on_read(self):
        out_file = filedialog.asksaveasfilename(defaultextension=".bin", filetypes=[("Binary", "*.bin")])
        if not out_file:
            return

        def target(port, callback):
            return core.read_flash(port, out_file, baud=self.selected_baud(), log_callback=callback)

        self._run_task("Read Flash", target, None)

    def on_write(self):
        bin_file = filedialog.askopenfilename(filetypes=[("Binary", "*.bin"), ("All files", "*.*")])
        if not bin_file:
            return

        def target(port, callback):
            return core.write_flash(
                port, bin_file, baud=self.selected_baud(), flash_mode=self.selected_flash_mode(),
                log_callback=callback,
            )

        self._run_task("Write Flash", target, None)

    def on_erase(self):
        if not messagebox.askyesno("Erase Flash", "This will erase ALL flash contents on the selected board. Continue?"):
            return

        def target(port, callback):
            return core.erase_flash(port, baud=self.selected_baud(), log_callback=callback)

        self._run_task("Erase Flash", target, None)

    def on_monitor_toggle(self):
        if self.monitor_active:
            self.monitor_stop_event.set()
            self.monitor_active = False
            self.monitor_button.configure(text="Start Monitor")
            self.status_var.set("Monitor stopped")
            for b in self.buttons:
                b.state(["!disabled"])
            return

        if self.worker_running:
            messagebox.showinfo("Busy", "Another operation is already running.")
            return
        port = self.selected_port()
        if not port:
            return

        self.monitor_stop_event = threading.Event()
        log_file = self._open_log("monitor")

        def callback(line):
            self._log_line(line)
            log_file.write(line)

        monitor_baud = self.selected_baud() or 115200  # "Default" isn't meaningful for a raw serial connection

        def worker():
            try:
                core.monitor_serial(port, monitor_baud, callback, self.monitor_stop_event)
            finally:
                log_file.close()

        threading.Thread(target=worker, daemon=True).start()
        self.monitor_active = True
        self.monitor_button.configure(text="Stop Monitor")
        self.status_var.set(f"Monitoring {port}...")
        for b in self.buttons:
            b.state(["disabled"])

    def on_device_info(self):
        port = self.selected_port()
        if not port:
            return
        info = core.device_info(port)
        if not info:
            messagebox.showerror("Device Info", f"No such port: {port}")
            return
        log_file = self._open_log("device_info")
        lines = [f"Device info for {port}:\n"]
        for key, value in info.items():
            lines.append(f"  {key}: {value}\n")
        for line in lines:
            self._log_line(line)
            log_file.write(line)
        log_file.close()
        self.status_var.set(f"Device info: {info.get('manufacturer', '-')} {info.get('vid_pid', '-')}")

    def on_export_log(self):
        content = self.log_text.get("1.0", "end-1c")
        if not content.strip():
            messagebox.showinfo("Export Log", "Log is empty — nothing to export.")
            return
        out_file = filedialog.asksaveasfilename(
            defaultextension=".log",
            filetypes=[("Log files", "*.log"), ("Text files", "*.txt"), ("All files", "*.*")],
        )
        if not out_file:
            return
        with open(out_file, "w", encoding="utf-8") as f:
            f.write(content)
        self.status_var.set(f"Log exported to {out_file}")

    def on_clear_log(self):
        self.log_text.configure(state="normal")
        self.log_text.delete("1.0", "end")
        self.log_text.configure(state="disabled")
        self.status_var.set("Log cleared")

    def on_save_board_info(self):
        if all(self._get_info_value(key) == "-" for key in self.info_labels):
            messagebox.showinfo("Save Board Info", "No board info yet — run Identify first.")
            return
        out_file = filedialog.asksaveasfilename(
            defaultextension=".txt",
            filetypes=[("Text files", "*.txt"), ("All files", "*.*")],
        )
        if not out_file:
            return
        lines = [
            f"Port: {self.port_var.get()}",
            f"Saved: {time.strftime('%Y-%m-%d %H:%M:%S')}",
            "",
        ]
        for key in self.info_labels:
            lines.append(f"{key}: {self._get_info_value(key)}")
        with open(out_file, "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")
        self.status_var.set(f"Board info saved to {out_file}")


def main():
    root = tk.Tk()
    EspManagerApp(root)
    root.mainloop()


if __name__ == "__main__":
    main()
