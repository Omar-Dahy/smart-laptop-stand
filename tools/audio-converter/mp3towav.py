import tkinter as tk
from tkinter import filedialog, messagebox
from pydub import AudioSegment
import os

import sys
import os

# عشان pydub يلاقي ffmpeg لما يتشغل كـ EXE
if getattr(sys, 'frozen', False):
    base_path = sys._MEIPASS
else:
    base_path = os.path.dirname(__file__)

ffmpeg_path = os.path.join(base_path, "ffmpeg.exe")
ffprobe_path = os.path.join(base_path, "ffprobe.exe")

#from pydub import AudioSegment
AudioSegment.converter = ffmpeg_path
AudioSegment.ffprobe = ffprobe_path


# Desired audio specs
TARGET_SAMPLE_RATE = 44100  # 44.1 kHz
TARGET_CHANNELS = 1         # Mono
TARGET_BIT_DEPTH = 16       # 16-bit PCM

class AudioConverterApp:
    def __init__(self, root):
        self.root = root
        self.root.title("MP3 → WAV Converter")
        self.root.geometry("450x300")

        self.mp3_file = ""
        self.wav_file = ""

        # Browse MP3 button
        self.browse_btn = tk.Button(root, text="Browse MP3", command=self.browse_file)
        self.browse_btn.pack(pady=10)

        # Trim controls
        trim_frame = tk.Frame(root)
        trim_frame.pack(pady=5)
        tk.Label(trim_frame, text="Trim Start (sec):").grid(row=0, column=0)
        tk.Label(trim_frame, text="Trim End (sec):").grid(row=1, column=0)
        self.trim_start_entry = tk.Entry(trim_frame, width=10)
        self.trim_start_entry.grid(row=0, column=1)
        self.trim_end_entry = tk.Entry(trim_frame, width=10)
        self.trim_end_entry.grid(row=1, column=1)

        # Convert button
        self.convert_btn = tk.Button(root, text="Convert", command=self.convert_audio)
        self.convert_btn.pack(pady=10)

        # Save button
        self.download_btn = tk.Button(root, text="Save As", command=self.save_file)
        self.download_btn.pack(pady=10)

    def browse_file(self):
        file_path = filedialog.askopenfilename(
            title="Select MP3 file",
            filetypes=[("MP3 Files", "*.mp3")]
        )
        if file_path:
            self.mp3_file = file_path
            messagebox.showinfo("Selected", f"Selected file:\n{os.path.basename(file_path)}")

    def convert_audio(self):
        if not self.mp3_file:
            messagebox.showerror("Error", "No MP3 file selected!")
            return

        try:
            audio = AudioSegment.from_mp3(self.mp3_file)

            # Apply trim if provided
            start_sec = self.trim_start_entry.get()
            end_sec = self.trim_end_entry.get()
            if start_sec:
                start_ms = max(0, int(float(start_sec) * 1000))
            else:
                start_ms = 0
            if end_sec:
                end_ms = min(len(audio), int(float(end_sec) * 1000))
            else:
                end_ms = len(audio)

            audio = audio[start_ms:end_ms]

            # Apply target specs
            audio = audio.set_frame_rate(TARGET_SAMPLE_RATE)
            audio = audio.set_channels(TARGET_CHANNELS)
            audio = audio.set_sample_width(TARGET_BIT_DEPTH // 8)

            # Save as temporary WAV in same folder
            self.wav_file = os.path.join(os.path.dirname(self.mp3_file), "converted.wav")
            audio.export(self.wav_file, format="wav")

            # Show resulting duration and size
            file_size_kb = os.path.getsize(self.wav_file) / 1024
            duration_sec = len(audio) / 1000
            messagebox.showinfo(
                "Success",
                f"Audio converted!\nTemporary file:\n{self.wav_file}\n"
                f"Duration: {duration_sec:.2f} sec\nSize: {file_size_kb:.1f} KB"
            )
        except Exception as exc:  # pylint: disable=broad-except
            messagebox.showerror("Error", f"Failed to convert audio:\n{str(exc)}")

    def save_file(self):
        if not self.wav_file or not os.path.exists(self.wav_file):
            messagebox.showerror("Error", "No WAV file to save! Convert first.")
            return

        save_path = filedialog.asksaveasfilename(
            defaultextension=".wav",
            filetypes=[("WAV Files", "*.wav")],
            title="Save WAV File"
        )
        if save_path:
            try:
                os.rename(self.wav_file, save_path)
                messagebox.showinfo("Saved", f"File saved as:\n{save_path}")
                self.wav_file = ""  # clear temp reference
            except Exception as exc:  # pylint: disable=broad-except
                messagebox.showerror("Error", f"Failed to save file:\n{str(exc)}")

if __name__ == "__main__":
    root = tk.Tk()
    app = AudioConverterApp(root)
    root.mainloop()
