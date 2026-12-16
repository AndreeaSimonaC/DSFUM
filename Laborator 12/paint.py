import tkinter as tk
from tkinter import ttk, messagebox

import serial
from serial.tools import list_ports

WIDTH, HEIGHT = 128, 160
SCALE = 3


class PaintApp:

    def __init__(self, root):
        self.root = root
        self.root.title("ESP32 Mini Paint")

        self.connection = None
        self.color = "#000000"
        self.last_point = None

        self.port = ttk.Combobox(root, width=17, state="readonly")
        self.port["values"] = [
            p.device for p in list_ports.comports()
        ]
        if self.port["values"]:
            self.port.current(0)
        self.port.pack(pady=5)

        ttk.Button(
            root, text="Connect", command=self.connect
        ).pack()

        self.canvas = tk.Canvas(
            root,
            width=WIDTH * SCALE,
            height=HEIGHT * SCALE,
            bg="white",
            cursor="cross",
        )
        self.canvas.pack(padx=10, pady=10)

        self.canvas.bind("<Button-1>", self.start_draw)
        self.canvas.bind("<B1-Motion>", self.draw)
        self.canvas.bind("<ButtonRelease-1>", self.stop_draw)

        toolbar = tk.Frame(root)
        toolbar.pack(pady=5)

        for color in ("black", "red", "green", "blue", "yellow"):
            tk.Button(
                toolbar,
                bg=color,
                width=4,
                command=lambda c=color: self.set_color(c),
            ).pack(side="left", padx=3)

        ttk.Button(
            root, text="Clear", command=self.clear
        ).pack(pady=8)

        root.protocol("WM_DELETE_WINDOW", self.close)

    def connect(self):
        try:
            if self.connection:
                self.connection.close()
            self.connection = serial.Serial(
                self.port.get(), 115200, timeout=1
            )
            messagebox.showinfo("Connected", "ESP32 connected!")
        except serial.SerialException as error:
            messagebox.showerror("Connection error", str(error))

    def set_color(self, color):
        self.color = color

    def get_point(self, event):
        x = max(0, min(WIDTH - 1, event.x // SCALE))
        y = max(0, min(HEIGHT - 1, event.y // SCALE))
        return x, y

    def rgb565(self):
        r, g, b = self.root.winfo_rgb(self.color)
        r, g, b = r >> 8, g >> 8, b >> 8
        return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)

    def send_line(self, x1, y1, x2, y2):
        if self.connection and self.connection.is_open:
            command = (
                f"L,{x1},{y1},{x2},{y2},{self.rgb565()}\n"
            )
            try:
                self.connection.write(command.encode())
            except serial.SerialException:
                self.connection = None

    def start_draw(self, event):
        self.last_point = self.get_point(event)
        x, y = self.last_point
        self.paint_line(x, y, x, y)

    def paint_line(self, x1, y1, x2, y2):
        self.canvas.create_line(
            x1 * SCALE + SCALE // 2,
            y1 * SCALE + SCALE // 2,
            x2 * SCALE + SCALE // 2,
            y2 * SCALE + SCALE // 2,
            fill=self.color,
            width=SCALE,
            capstyle=tk.ROUND,
        )
        self.send_line(x1, y1, x2, y2)

    def draw(self, event):
        if self.last_point is None:
            return

        x1, y1 = self.last_point
        x2, y2 = self.get_point(event)
        self.paint_line(x1, y1, x2, y2)
        self.last_point = (x2, y2)

    def stop_draw(self, event):
        self.last_point = None

    def clear(self):
        self.canvas.delete("all")
        if self.connection and self.connection.is_open:
            self.connection.write(b"C\n")

    def close(self):
        if self.connection:
            self.connection.close()
        self.root.destroy()


if __name__ == "__main__":
    root = tk.Tk()
    PaintApp(root)
    root.mainloop()