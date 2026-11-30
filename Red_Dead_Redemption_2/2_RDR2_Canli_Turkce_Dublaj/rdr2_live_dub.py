import asyncio
import difflib
import os
import re
import sys
import tempfile
import time
import numpy as np
from PIL import Image
import pygame
import edge_tts

try:
    import mss
except ImportError:
    mss = None

try:
    import dxcam
except ImportError:
    dxcam = None

from winrt.windows.globalization import Language
from winrt.windows.graphics.imaging import BitmapPixelFormat, SoftwareBitmap
from winrt.windows.media.ocr import OcrEngine
from winrt.windows.storage.streams import DataWriter


# ======================== AYARLAR ========================
SUB_TOP_RATIO = 0.72
SUB_BOTTOM_RATIO = 0.98
SUB_LEFT_RATIO = 0.05
SUB_RIGHT_RATIO = 0.95

MALE_VOICE = "tr-TR-AhmetNeural"
FEMALE_VOICE = "tr-TR-EmelNeural"
SPEECH_RATE = "+18%"

SCAN_INTERVAL = 0.25
SIMILARITY_THRESHOLD = 0.72
MIN_TEXT_LENGTH = 5

LOG_PATH = os.path.join(os.path.dirname(os.path.abspath(__file__)), "dub_log.txt")

FEMALE_SPEAKERS = {
    "sadie", "abigail", "karen", "tilly", "mary", "mary-beth", "mary beth",
    "molly", "susan", "grimshaw", "penelope", "charlotte", "catherine",
    "edith", "downes", "lillian", "bonnie", "agnes", "mrs", "miss",
    "bayan", "kadin", "kiz", "hemsire", "rahibe", "anne"
}

IGNORE_PATTERNS = [
    r"^\s*$",
    r"^[0-9\s\.\,\:\-\+\/\$%]+$",
    r"^(beat|press|hold|bas|tut|yukle|kaydet|harita|map|story|hikaye|devam|geri|iptal|tamam)$",
]
# =========================================================


def log(msg: str):
    ts = time.strftime("%H:%M:%S")
    line = f"[{ts}] {msg}"
    print(line, flush=True)
    try:
        with open(LOG_PATH, "a", encoding="utf-8") as f:
            f.write(line + "\n")
    except Exception:
        pass


def preprocess_subtitle_array(rgb_arr: np.ndarray) -> Image.Image:
    """RDR2 beyaz/acik gri/sari altyazilarini arka plandan ayirir."""
    r = rgb_arr[:, :, 0].astype(np.int16)
    g = rgb_arr[:, :, 1].astype(np.int16)
    b = rgb_arr[:, :, 2].astype(np.int16)

    max_c = np.maximum(np.maximum(r, g), b)
    min_c = np.minimum(np.minimum(r, g), b)

    is_white = (r > 165) & (g > 165) & (b > 160) & ((max_c - min_c) < 55)
    is_yellow = (r > 180) & (g > 160) & (b < 140)
    mask = is_white | is_yellow

    out = np.where(mask, 0, 255).astype(np.uint8)
    pil_l = Image.fromarray(out, mode="L")
    w, h = pil_l.size
    pil_l = pil_l.resize((w * 2, h * 2), Image.Resampling.BILINEAR)
    return pil_l.convert("RGBA")


async def run_windows_ocr(engine: OcrEngine, pil_rgba: Image.Image) -> str:
    w, h = pil_rgba.size
    raw_bytes = pil_rgba.tobytes()

    writer = DataWriter()
    writer.write_bytes(raw_bytes)
    buf = writer.detach_buffer()

    bitmap = SoftwareBitmap.create_copy_from_buffer(
        buf, BitmapPixelFormat.RGBA8, w, h
    )
    result = await engine.recognize_async(bitmap)
    return result.text.strip()


def clean_and_parse_dialogue(raw_text: str):
    text = re.sub(r"\s+", " ", raw_text).strip()
    text = re.sub(r"^[^A-Za-zÇĞİÖŞÜçğıöşü0-9\"'«]+", "", text)
    text = re.sub(r"[^A-Za-zÇĞİÖŞÜçğıöşü0-9\.\!\?\"'»]+$", "", text).strip()

    # Cok fazla rastgele sembol varsa (arka plan gurultusu) yoksay
    letters = len(re.findall(r"[A-Za-zÇĞİÖŞÜçğıöşü]", text))
    if letters < 4 or len(text) < MIN_TEXT_LENGTH:
        return "", MALE_VOICE, "-2Hz"

    lower_full = text.lower()
    for pat in IGNORE_PATTERNS:
        if re.match(pat, lower_full):
            return "", MALE_VOICE, "-2Hz"

    voice = MALE_VOICE
    pitch = "-2Hz"

    # Konusmaci adi varsa (istege bagli) ayikla
    m = re.match(r"^([A-Za-zÇĞİÖŞÜçğıöşü\.\-\s]{2,22}):\s*(.+)$", text)
    if m:
        speaker = m.group(1).strip().lower()
        spoken_text = m.group(2).strip()
        if any(f in speaker for f in FEMALE_SPEAKERS):
            voice = FEMALE_VOICE
            pitch = "+0Hz"
        text = spoken_text

    if len(text) < MIN_TEXT_LENGTH:
        return "", voice, pitch

    return text, voice, pitch


def is_similar(a: str, b: str) -> bool:
    if not a or not b:
        return False
    return difflib.SequenceMatcher(None, a.lower(), b.lower()).ratio() >= SIMILARITY_THRESHOLD


async def synthesize_mp3(text: str, voice: str, pitch: str, out_path: str):
    communicate = edge_tts.Communicate(text, voice=voice, rate=SPEECH_RATE, pitch=pitch)
    await communicate.save(out_path)


def play_mp3(path: str):
    try:
        if pygame.mixer.music.get_busy():
            pygame.mixer.music.stop()
        pygame.mixer.music.unload()
    except Exception:
        pass
    pygame.mixer.music.load(path)
    pygame.mixer.music.set_volume(1.0)
    pygame.mixer.music.play()


class ScreenCapturer:
    """Once mss (her kareyi aninda verir), hata verirse dxcam (DXGI) yedek motoru."""
    def __init__(self):
        self.sct = None
        self.cam = None
        self.width = 1920
        self.height = 1080
        self.mode = "none"

        if mss is not None:
            try:
                self.sct = mss.MSS()
                mon = self.sct.monitors[1]
                self.width = mon["width"]
                self.height = mon["height"]
                self.mode = "mss"
            except Exception as ex:
                log(f"[UYARI] mss baslatilamadi: {ex}")
                self.sct = None

        self.left = int(self.width * SUB_LEFT_RATIO)
        self.top = int(self.height * SUB_TOP_RATIO)
        self.right = int(self.width * SUB_RIGHT_RATIO)
        self.bottom = int(self.height * SUB_BOTTOM_RATIO)
        self.mss_fail_count = 0

    def _switch_to_dxcam(self):
        if self.cam is not None or dxcam is None:
            return
        try:
            self.cam = dxcam.create(output_color="RGB")
            self.mode = "dxcam"
            log("[INFO] dxcam (DXGI GPU yakalama) motoruna gecildi.")
        except Exception as ex:
            log(f"[UYARI] dxcam gecisi basarisiz: {ex}")

    def grab(self):
        if self.mode == "mss" and self.sct is not None:
            try:
                region = {
                    "left": self.left,
                    "top": self.top,
                    "width": self.right - self.left,
                    "height": self.bottom - self.top,
                }
                shot = self.sct.grab(region)
                self.mss_fail_count = 0
                img = Image.frombytes("RGB", shot.size, shot.bgra, "raw", "BGRX")
                return np.array(img)
            except Exception as ex:
                self.mss_fail_count += 1
                if self.mss_fail_count == 1:
                    log(f"[UYARI] mss yakalama hatasi: {ex}")
                if self.mss_fail_count >= 3:
                    self._switch_to_dxcam()
                return None

        if self.mode == "dxcam" and self.cam is not None:
            try:
                return self.cam.grab(region=(self.left, self.top, self.right, self.bottom))
            except Exception as ex:
                log(f"[UYARI] dxcam yakalama hatasi: {ex}")
                return None

        return None

    def close(self):
        try:
            if self.cam is not None:
                self.cam.release()
            if self.sct is not None:
                self.sct.close()
        except Exception:
            pass


async def main():
    # Eski logu temizle
    try:
        with open(LOG_PATH, "w", encoding="utf-8") as f:
            f.write("=== RDR2 Canli Turkce Dublaj Log ===\n")
    except Exception:
        pass

    log("RDR2 - Canli Yapay Zeka Turkce Dublaj baslatiliyor...")

    lang = Language("tr")
    if not OcrEngine.is_language_supported(lang):
        log("[HATA] Windows Turkce OCR dili bulunamadi!")
        return
    ocr_engine = OcrEngine.try_create_from_language(lang)

    pygame.mixer.init()
    capturer = ScreenCapturer()
    log(f"[OK] Yakalama motoru: {capturer.mode} ({capturer.width}x{capturer.height})")
    log(f"[OK] Altyazi bolgesi: ({capturer.left},{capturer.top}) -> ({capturer.right},{capturer.bottom})")

    temp_dir = tempfile.mkdtemp(prefix="rdr2_dub_")
    toggle_idx = 0

    # Baslangic ses testi (hoparlorden duyuluyorsa ses sistemi 100% calisiyor demektir)
    try:
        hello_mp3 = os.path.join(temp_dir, "hello.mp3")
        await synthesize_mp3("Canlı Türkçe dublaj hazır!", MALE_VOICE, "-2Hz", hello_mp3)
        play_mp3(hello_mp3)
        log("[OK] Baslangic ses testi calindi: 'Canlı Türkçe dublaj hazır!'")
    except Exception as ex:
        log(f"[SES HATA] Baslangic sesi calinamadi: {ex}")

    last_spoken = ""
    last_ocr_log = ""
    frame_ok_logged = False

    try:
        while True:
            t0 = time.perf_counter()
            frame = capturer.grab()

            if frame is not None:
                if not frame_ok_logged:
                    frame_ok_logged = True
                    log(f"[OK] Ilk ekran karesi yakalandi! Boyut: {frame.shape}, Ort. Parlaklik: {frame.mean():.1f}")

                # 1. Maskeli (beyaz altyazi odakli) OCR
                proc_img = preprocess_subtitle_array(frame)
                raw_proc = await run_windows_ocr(ocr_engine, proc_img)

                # 2. Yeterli degilse dogrudan ham goruntuden OCR
                raw_text = raw_proc
                if len(raw_proc) < 8:
                    pil_direct = Image.fromarray(frame, mode="RGB").convert("RGBA")
                    raw_direct = await run_windows_ocr(ocr_engine, pil_direct)
                    if len(raw_direct) > len(raw_text):
                        raw_text = raw_direct

                if raw_text and raw_text != last_ocr_log:
                    last_ocr_log = raw_text
                    log(f"[OCR] {raw_text}")

                clean_text, voice, pitch = clean_and_parse_dialogue(raw_text)

                if clean_text and not is_similar(clean_text, last_spoken):
                    last_spoken = clean_text
                    log(f"[SESLENDIRILIYOR] {clean_text}")

                    toggle_idx = 1 - toggle_idx
                    mp3_path = os.path.join(temp_dir, f"line_{toggle_idx}.mp3")
                    try:
                        await synthesize_mp3(clean_text, voice, pitch, mp3_path)
                        play_mp3(mp3_path)
                    except Exception as ex:
                        log(f"[SES HATA] {ex}")

            elapsed = time.perf_counter() - t0
            await asyncio.sleep(max(0.05, SCAN_INTERVAL - elapsed))
    except KeyboardInterrupt:
        log("[INFO] Kapatiliyor...")
    finally:
        capturer.close()
        pygame.mixer.quit()


if __name__ == "__main__":
    if sys.platform == "win32":
        asyncio.set_event_loop_policy(asyncio.WindowsSelectorEventLoopPolicy())
    asyncio.run(main())
