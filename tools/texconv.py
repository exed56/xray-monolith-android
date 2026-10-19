#!/usr/bin/env python3
"""texconv.py — конвертер текстур OpenXRay в KTX1 (ASTC/ETC2) для Android-сборки.

Вход:  .dds / .tga / .png / .bmp / .jpg (один файл — одна текстура).
Выход: KTX1-контейнер с полной mip-цепочкой.

Почему KTX1, а не KTX2: движковый загрузчик (glTexture.cpp) читает контейнеры
через gli (Externals/gli), а gli поддерживает только KTX1 (FOURCC "KTX 11").
KTX2 gli не читает. Поэтому скрипт не полагается на формат вывода кодеков, а
сам собирает KTX1: каждый mip-уровень сжимается astcenc (ASTC) или EtcTool
(ETC2), payload извлекается и упаковывается в KTX1 с заголовком, который
понимают gli и glTexture.cpp.

Расширения-слоты (по ним glTexture.cpp выбирает контейнер по возможностям GPU):
  * .ktx2 — слот «ASTC» (Adreno/Mali с ASTC; содержимое всё равно KTX1);
  * .ktx  — слот «ETC2» (обязателен в GLES 3.0);
  * .dds  — исходники в APK не кладём, остаются как fallback при отсутствии
            сжатых текстур.

Зависимости:
  * astcenc (ARM)               — для --format astc, см. README astc-encoder;
  * etc2comp / EtcTool (Google) — для --format etc2;
  * Pillow                      — декодирование DDS/TGA/PNG и mip-цепочка.

Использование:
  python3 tools/texconv.py --src gamedata/textures --out res/soc/gamedata/textures \\
      --format astc --block 4x4 --quality medium --jobs 4
  python3 tools/texconv.py --src gamedata/textures --out res/cop/gamedata/textures --format etc2
"""

import argparse
import concurrent.futures
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

try:
    from PIL import Image
except ImportError:
    Image = None

# ---------------------------------------------------------------------------
# KTX1 / GL константы
# ---------------------------------------------------------------------------

KTX1_IDENTIFIER = b"\xABKTX 11\xBB\r\n\x1A\n"

GL_RGBA = 0x1908
GL_COMPRESSED_RGBA8_ETC2_EAC = 0x9278

ASTC_INTERNAL_FORMATS = {
    "4x4": 0x93B0, "5x4": 0x93B1, "5x5": 0x93B2, "6x5": 0x93B3,
    "6x6": 0x93B4, "8x5": 0x93B5, "8x6": 0x93B6, "8x8": 0x93B7,
    "10x5": 0x93B8, "10x6": 0x93B9, "10x8": 0x93BA, "10x10": 0x93BB,
    "12x10": 0x93BC, "12x12": 0x93BD,
}
ASTC_BLOCK_DIMS = {k: tuple(int(v) for v in k.split("x")) for k in ASTC_INTERNAL_FORMATS}

# Совместимость с прежним API (использовался в convert_gamedata.py).
ASTC_BLOCKS = {k: ASTC_BLOCK_DIMS[k] for k in ASTC_INTERNAL_FORMATS}
ETC2_FORMATS = {"etc2_rgba8": "RGBA8", "etc1_rgb8": "RGB8"}

# DDS caps2
DDSCAPS2_CUBEMAP = 0x200
DDSCAPS2_VOLUME = 0x200000

DEFAULT_ETC2_EFFORT = 40


class SkipTexture(Exception):
    """Текстура, которую нельзя конвертировать (cubemap/3D/нечитаемый файл).

    Такие файлы остаются в исходном виде: движок загрузит их .dds-fallback'ом.
    """


# ---------------------------------------------------------------------------
# Вспомогательные утилиты
# ---------------------------------------------------------------------------

def which(program):
    return shutil.which(program)


def run(cmd):
    """Выполнить команду, вернуть CompletedProcess (text)."""
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                          text=True, errors="replace")


def _dds_is_non_2d(path):
    """Cubemap/volume DDS не конвертируем: Pillow читает только 2D-грань/срез."""
    try:
        with open(path, "rb") as f:
            head = f.read(128)
    except OSError:
        return False
    if len(head) < 128 or head[:4] != b"DDS ":
        return False
    caps2 = struct.unpack_from("<I", head, 112)[0]
    return bool(caps2 & (DDSCAPS2_CUBEMAP | DDSCAPS2_VOLUME))


def load_source_image(path):
    """Загрузить исходную текстуру в RGBA (Pillow декодирует DDS/TGA/PNG/BMP/JPG)."""
    if Image is None:
        raise RuntimeError("Pillow не установлен: pip3 install Pillow")
    path = Path(path)
    if path.suffix.lower() == ".dds" and _dds_is_non_2d(path):
        raise SkipTexture("cubemap/3D DDS")
    try:
        img = Image.open(path)
        img.load()
    except Exception as e:
        raise SkipTexture(f"Pillow не смог прочитать: {e}")
    return img.convert("RGBA")


def make_mip_chain(img):
    """Полная mip-цепочка до 1x1 (BOX = усреднение 2x2 при уменьшении вдвое)."""
    levels = [img]
    w, h = img.size
    while w > 1 or h > 1:
        w = max(1, w // 2)
        h = max(1, h // 2)
        levels.append(img.resize((w, h), Image.BOX))
    return levels


def _expected_payload_size(width, height, block_w, block_h, bytes_per_block):
    blocks = ((width + block_w - 1) // block_w) * ((height + block_h - 1) // block_h)
    return blocks * bytes_per_block


# ---------------------------------------------------------------------------
# Кодеки: сжатие одного mip-уровня в KTX1 (временный файл)
# ---------------------------------------------------------------------------

def _encode_astc_level(astcenc, png_path, out_ktx, block, quality):
    """astcenc 3.x/4.x: -cl in out.ktx block -preset; 2.x: in out.ktx block preset."""
    attempts = (
        [astcenc, "-cl", png_path, out_ktx, block, f"-{quality}"],
        [astcenc, png_path, out_ktx, block, quality],
    )
    proc = None
    for cmd in attempts:
        proc = run(cmd)
        if proc.returncode == 0 and os.path.exists(out_ktx) and os.path.getsize(out_ktx) > 0:
            return
    reason = (proc.stderr or proc.stdout or "").strip() if proc else "нет запуска"
    raise RuntimeError(f"astcenc: {reason}")


def _encode_etc2_level(etc2comp, png_path, out_ktx, effort, jobs):
    """EtcTool: EtcTool src.png -format RGBA8 -output out.ktx [-effort N] [-jobs N]."""
    base = [etc2comp, png_path, "-format", "RGBA8", "-output", out_ktx]
    attempts = []
    extra = ["-effort", str(effort)]
    if jobs and jobs > 1:
        extra += ["-jobs", str(jobs)]
    attempts.append(base + extra)
    attempts.append(base)
    # Вариант синтаксиса, встречавшийся в старых сборках.
    attempts.append([etc2comp, "-format", "RGBA8", "-source", png_path, "-destination", out_ktx])

    proc = None
    for cmd in attempts:
        proc = run(cmd)
        if proc.returncode == 0 and os.path.exists(out_ktx) and os.path.getsize(out_ktx) > 0:
            return
    reason = (proc.stderr or proc.stdout or "").strip() if proc else "нет запуска"
    raise RuntimeError(f"etc2comp/EtcTool: {reason}")


# ---------------------------------------------------------------------------
# KTX1: чтение (payload уровня от кодека) и запись (наш контейнер для gli)
# ---------------------------------------------------------------------------

def _parse_ktx1_single_level(path):
    """Извлечь (w, h, glInternalFormat, payload) первого уровня из KTX1-файла кодека."""
    data = Path(path).read_bytes()
    if not data.startswith(KTX1_IDENTIFIER):
        raise RuntimeError("кодек выдал не KTX1-контейнер")
    if len(data) < 12 + 52:
        raise RuntimeError("обрезанный KTX1-файл")
    (_, _gltype, _gltypesize, _glformat, internal, _base,
     w, h, _d, _arrays, _faces, mips, kv_bytes) = struct.unpack_from("<13I", data, 12)
    if mips < 1:
        raise RuntimeError("KTX1 без mip-уровней")
    off = 12 + 52 + kv_bytes
    (image_size,) = struct.unpack_from("<I", data, off)
    off += 4
    payload = data[off:off + image_size]
    if len(payload) != image_size:
        raise RuntimeError("KTX1: payload короче заявленного размера")
    return w, h, internal, payload


def write_ktx1(out_path, internal_format, width, height, level_payloads):
    """Собрать KTX1 с полной mip-цепочкой (формат, который читает gli).

    Заголовок: glType=0, glFormat=0 (сжатые форматы), glBaseInternalFormat=GL_RGBA.
    Уровни: [u32 размер][данные][padding до 4] — ровно та раскладка, которую
    ожидает gli/core/load_ktx.inl (load_ktx10).
    """
    header = struct.pack(
        "<13I",
        0x04030201,    # endianness
        0,             # glType (сжатый формат)
        1,             # glTypeSize
        0,             # glFormat (сжатый формат)
        internal_format,
        GL_RGBA,       # glBaseInternalFormat
        width, height,
        0,             # pixelDepth
        0,             # numberOfArrayElements
        1,             # numberOfFaces
        len(level_payloads),
        0,             # bytesOfKeyValueData
    )
    buf = bytearray(KTX1_IDENTIFIER)
    buf += header
    for payload in level_payloads:
        buf += struct.pack("<I", len(payload))
        buf += payload
        buf += b"\x00" * ((-len(payload)) % 4)
    Path(out_path).write_bytes(bytes(buf))


# ---------------------------------------------------------------------------
# Публичные конвертеры (API совместим с convert_gamedata.py)
# ---------------------------------------------------------------------------

def convert_astc(infile, outfile, block="4x4", quality="medium", tmpdir=None):
    """Конвертация одной текстуры в KTX1 с ASTC payload (слот .ktx2)."""
    astcenc = which("astcenc") or which("astcenc-cli")
    if not astcenc:
        raise RuntimeError("astcenc не найден в PATH (ARM astc-encoder)")
    if block not in ASTC_INTERNAL_FORMATS:
        raise RuntimeError(f"неподдерживаемый блок ASTC: {block}")

    img = load_source_image(infile)
    block_w, block_h = ASTC_BLOCK_DIMS[block]
    own_tmp = tmpdir is None
    tmpdir = Path(tmpdir) if tmpdir else Path(tempfile.mkdtemp(prefix="texconv_"))
    try:
        payloads = []
        for level_index, level_img in enumerate(make_mip_chain(img)):
            png = tmpdir / f"lvl{level_index}.png"
            ktx = tmpdir / f"lvl{level_index}.ktx"
            level_img.save(png, "PNG")
            _encode_astc_level(astcenc, str(png), str(ktx), block, quality)
            w, h, internal, payload = _parse_ktx1_single_level(ktx)
            if internal != ASTC_INTERNAL_FORMATS[block]:
                raise RuntimeError(
                    f"astcenc вернул internal=0x{internal:x}, ожидался 0x{ASTC_INTERNAL_FORMATS[block]:x}")
            expected = _expected_payload_size(w, h, block_w, block_h, 16)
            if len(payload) != expected:
                raise RuntimeError(f"ASTC payload {len(payload)} байт, ожидалось {expected}")
            payloads.append(payload)
        write_ktx1(outfile, ASTC_INTERNAL_FORMATS[block], img.size[0], img.size[1], payloads)
    finally:
        if own_tmp:
            shutil.rmtree(tmpdir, ignore_errors=True)


def convert_etc2(infile, outfile, format="etc2_rgba8", tmpdir=None,
                 effort=DEFAULT_ETC2_EFFORT, jobs=1):
    """Конвертация одной текстуры в KTX1 с ETC2 RGBA8 payload (слот .ktx)."""
    etc2comp = which("etc2comp") or which("etc2comp-cli") or which("EtcTool")
    if not etc2comp:
        raise RuntimeError("etc2comp/EtcTool не найден в PATH (google/etc2comp)")
    if format not in ("etc2_rgba8", "RGBA8"):
        raise RuntimeError("поддерживается только etc2_rgba8 (RGBA8)")

    img = load_source_image(infile)
    own_tmp = tmpdir is None
    tmpdir = Path(tmpdir) if tmpdir else Path(tempfile.mkdtemp(prefix="texconv_"))
    try:
        payloads = []
        for level_index, level_img in enumerate(make_mip_chain(img)):
            png = tmpdir / f"lvl{level_index}.png"
            ktx = tmpdir / f"lvl{level_index}.ktx"
            level_img.save(png, "PNG")
            _encode_etc2_level(etc2comp, str(png), str(ktx), effort, jobs)
            w, h, internal, payload = _parse_ktx1_single_level(ktx)
            if internal != GL_COMPRESSED_RGBA8_ETC2_EAC:
                raise RuntimeError(
                    f"EtcTool вернул internal=0x{internal:x}, ожидался 0x{GL_COMPRESSED_RGBA8_ETC2_EAC:x}")
            expected = _expected_payload_size(w, h, 4, 4, 16)
            if len(payload) != expected:
                raise RuntimeError(f"ETC2 payload {len(payload)} байт, ожидалось {expected}")
            payloads.append(payload)
        write_ktx1(outfile, GL_COMPRESSED_RGBA8_ETC2_EAC, img.size[0], img.size[1], payloads)
    finally:
        if own_tmp:
            shutil.rmtree(tmpdir, ignore_errors=True)


# ---------------------------------------------------------------------------
# Пакетный режим
# ---------------------------------------------------------------------------

SOURCE_EXTS = {".dds", ".tga", ".png", ".bmp", ".jpg", ".jpeg"}


def collect_files(src_dir):
    files = []
    for root, _, filenames in os.walk(src_dir):
        for name in filenames:
            if os.path.splitext(name)[1].lower() in SOURCE_EXTS:
                files.append(os.path.join(root, name))
    return sorted(files)


def _convert_one(infile, src_dir, out_dir, fmt, block, quality, etc_format,
                 skip_existing, effort, jobs):
    """Вернуть ('ok'|'skip'|'fail', инфо). Внутри потока, файлы не пересекаются."""
    rel = os.path.relpath(infile, src_dir)
    base = os.path.splitext(rel)[0]
    ext_out = ".ktx2" if fmt == "astc" else ".ktx"
    outfile = os.path.join(out_dir, base + ext_out)

    if skip_existing and os.path.exists(outfile):
        return "skip", "уже сконвертировано"

    try:
        os.makedirs(os.path.dirname(outfile) or out_dir, exist_ok=True)
        if fmt == "astc":
            convert_astc(infile, outfile, block=block, quality=quality)
        else:
            convert_etc2(infile, outfile, format=etc_format, effort=effort, jobs=1)
        return "ok", None
    except SkipTexture as e:
        return "skip", str(e)
    except Exception as e:
        return "fail", str(e)


def convert_all(src_dir, out_dir, fmt="astc", block="4x4", quality="medium",
                etc_format="etc2_rgba8", skip_existing=False, jobs=0,
                effort=DEFAULT_ETC2_EFFORT):
    os.makedirs(out_dir, exist_ok=True)

    files = collect_files(src_dir)
    print(f"[texconv] Найдено {len(files)} текстур в {src_dir}")
    if not files:
        return 0

    if jobs <= 0:
        jobs = max(1, (os.cpu_count() or 2) // 2)

    converted = skipped = failed = 0
    processed = 0
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        futures = [
            pool.submit(_convert_one, f, src_dir, out_dir, fmt, block, quality,
                        etc_format, skip_existing, effort, jobs)
            for f in files
        ]
        for future, infile in zip(concurrent.futures.as_completed(futures), files):
            status, info = future.result()
            processed += 1
            if status == "ok":
                converted += 1
            elif status == "skip":
                skipped += 1
            else:
                failed += 1
                print(f"[texconv] ОШИБКА {os.path.relpath(infile, src_dir)}: {info}",
                      file=sys.stderr)
            if processed % 100 == 0 or processed == len(files):
                print(f"[texconv] {processed}/{len(files)} "
                      f"(ok {converted}, skip {skipped}, fail {failed})")

    print(f"[texconv] Готово: сконвертировано {converted}, пропущено {skipped}, ошибок {failed}")
    return 0 if failed == 0 else 1


def main():
    parser = argparse.ArgumentParser(
        description="Конвертер текстур OpenXRay под Android (KTX1: ASTC/ETC2, полная mip-цепочка)")
    parser.add_argument("--src", required=True, help="Папка с исходными текстурами (gamedata/textures)")
    parser.add_argument("--out", required=True, help="Выходная папка (например res/soc/gamedata/textures)")
    parser.add_argument("--format", choices=["astc", "etc2"], default="astc",
                        help="Целевой формат сжатия (astc — общий для Adreno и Mali)")
    parser.add_argument("--block", choices=list(ASTC_INTERNAL_FORMATS.keys()), default="4x4",
                        help="Размер блока ASTC (4x4 — лучшее качество для мобилок)")
    parser.add_argument("--quality", choices=["fast", "medium", "thorough", "exhaustive"],
                        default="medium", help="Пресет качества astcenc")
    parser.add_argument("--etc-format", choices=list(ETC2_FORMATS.keys()), default="etc2_rgba8",
                        help="Формат ETC2 (если --format etc2)")
    parser.add_argument("--effort", type=int, default=DEFAULT_ETC2_EFFORT,
                        help="Effort EtcTool 0..100 (если --format etc2)")
    parser.add_argument("--jobs", type=int, default=0,
                        help="Число параллельных текстур (0 = авто: половина CPU)")
    parser.add_argument("--skip-existing", action="store_true",
                        help="Пропускать уже сконвертированные файлы")
    args = parser.parse_args()

    return convert_all(
        src_dir=args.src,
        out_dir=args.out,
        fmt=args.format,
        block=args.block,
        quality=args.quality,
        etc_format=args.etc_format,
        skip_existing=args.skip_existing,
        jobs=args.jobs,
        effort=args.effort,
    )


if __name__ == "__main__":
    sys.exit(main())
