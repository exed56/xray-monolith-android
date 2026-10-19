#!/usr/bin/env python3
"""
convert_gamedata.py — batch-convert game textures from .db archives to
ASTC .ktx2 / ETC2 .ktx for the Android build.

This is the desktop half of the texture pipeline, meant for building a
distribution: the results go into res/<mode>/gamedata/textures/ so they are
packed into the APK assets and extracted next to the game archives on first
start. Players never need it — the launcher converts the textures on the
device itself (libtexprep, see src/utils/texprep/) right before the first start
of a game, writing loose .ktx2 files next to the .db archives.

This script:
1. Extracts textures from OpenXRay .db archives using xrdb (if available)
2. Converts .dds / .tga / .png -> .ktx2 (ASTC) or .ktx (ETC2) using texconv.py
3. Places results in res/<mode>/gamedata/textures/

Usage:
    python3 tools/convert_gamedata.py --mode soc --db-path /path/to/gamedata.db0
    python3 tools/convert_gamedata.py --mode cop --db-path /path/to/levels/levels.db0 \\
        --format etc2 --jobs 8

Requirements:
    - Python 3.6+
    - Pillow
    - astcenc (in PATH) for --format astc, or EtcTool/etctool for --format etc2
    - texconv.py (same directory)
    - xrdb tool for archive extraction (optional — pre-extracted trees work too)
"""

import argparse
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

# Add parent directory to path so we can import texconv
sys.path.insert(0, str(Path(__file__).parent))
import texconv


def extract_db_archives(db_path, output_dir):
    """Extract .db archive contents using xrdb tool if available."""
    print(f"Extracting {db_path} -> {output_dir}")

    # Try xrdb first
    xrdb = shutil.which("xrdb")
    if xrdb:
        result = subprocess.run(
            [xrdb, "extract", db_path, output_dir],
            capture_output=True, text=True
        )
        if result.returncode == 0:
            return True
        print(f"xrdb failed: {result.stderr}")

    # Fallback: try unlzx
    unlzx = shutil.which("unlzx")
    if unlzx:
        result = subprocess.run(
            [unlzx, db_path, output_dir],
            capture_output=True, text=True
        )
        if result.returncode == 0:
            return True
        print(f"unlzx failed: {result.stderr}")

    print("No archive extractor found. Please extract manually.")
    return False


def main():
    parser = argparse.ArgumentParser(
        description="Convert .db archive textures to ASTC .ktx2 / ETC2 .ktx for the APK assets")
    parser.add_argument("--mode", choices=["soc", "cs", "cop"], required=True,
                        help="Game mode (determines output folder)")
    parser.add_argument("--db-path", required=True,
                        help="Path to .db archive file")
    parser.add_argument("--work-dir", default=None,
                        help="Working directory for extraction (default: temp)")
    parser.add_argument("--format", choices=["astc", "etc2"], default="astc",
                        help="Compression format (default: astc)")
    parser.add_argument("--block", choices=list(texconv.ASTC_INTERNAL_FORMATS.keys()),
                        default="4x4",
                        help="ASTC block size (default: 4x4)")
    parser.add_argument("--quality", choices=["fast", "medium", "thorough", "exhaustive"],
                        default="medium",
                        help="astcenc quality preset (default: medium)")
    parser.add_argument("--etc-format", choices=list(texconv.ETC2_FORMATS.keys()),
                        default="etc2_rgba8",
                        help="ETC2 format (with --format etc2)")
    parser.add_argument("--effort", type=int, default=texconv.DEFAULT_ETC2_EFFORT,
                        help="EtcTool effort 0..100 (with --format etc2)")
    parser.add_argument("--jobs", type=int, default=0,
                        help="Parallel textures (0 = auto: half of the CPUs)")
    parser.add_argument("--skip-existing", action="store_true",
                        help="Skip textures that were converted already")

    args = parser.parse_args()

    # Output goes into res/<mode>/gamedata/textures/ (the $game_textures$ overlay
    # shipped inside the APK assets and extracted next to the game archives).
    project_root = Path(__file__).parent.parent
    output_dir = project_root / "res" / args.mode / "gamedata" / "textures"

    # Extract to temp dir or specified work dir
    if args.work_dir:
        work_dir = Path(args.work_dir)
        work_dir.mkdir(parents=True, exist_ok=True)
    else:
        work_dir = Path(tempfile.mkdtemp(prefix="oxr_convert_"))

    # Archive extractors keep the original in-archive paths, so textures land
    # under <work>/textures/. Fall back to the work dir itself for pre-extracted
    # trees that were flattened.
    textures_dir = work_dir / "textures"
    if not textures_dir.is_dir():
        textures_dir = work_dir

    print("=== OpenXRay Texture Converter ===")
    print(f"Mode: {args.mode}")
    print(f"Archive: {args.db_path}")
    print(f"Format: {args.format} {args.block} ({args.quality})")
    print(f"Output: {output_dir}")
    print()

    # Extract archive
    if not extract_db_archives(args.db_path, str(work_dir)):
        print("Extraction failed. Exiting.")
        sys.exit(1)

    # Convert textures (texconv prints its own progress and summary)
    result = texconv.convert_all(
        src_dir=str(textures_dir),
        out_dir=str(output_dir),
        fmt=args.format,
        block=args.block,
        quality=args.quality,
        etc_format=args.etc_format,
        skip_existing=args.skip_existing,
        jobs=args.jobs,
        effort=args.effort,
    )

    # Cleanup temp dir if we created it
    if not args.work_dir:
        shutil.rmtree(work_dir, ignore_errors=True)

    print("\nDone. The output folder is packed into the APK assets as "
          "res/<mode>/gamedata/textures/.")
    return result


if __name__ == "__main__":
    sys.exit(main())
