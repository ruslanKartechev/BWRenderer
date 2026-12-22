import argparse
from pathlib import Path
from PIL import Image

TARGET_EXTENSIONS = {".tif", ".tiff"}


def convert_tifs_to_png(input_dir: Path, output_dir: Path, recursive: bool) -> None:
    pattern = "**/*" if recursive else "*"
    files = [
        p for p in input_dir.glob(pattern)
        if p.is_file() and p.suffix.lower() in TARGET_EXTENSIONS
    ]

    if not files:
        print(f"No TIFF files found in {input_dir}")
        return

    converted = 0
    for src_path in files:
        rel_path = src_path.relative_to(input_dir)
        dst_path = (output_dir / rel_path).with_suffix(".png")
        dst_path.parent.mkdir(parents=True, exist_ok=True)

        try:
            with Image.open(src_path) as img:
                if img.mode == "CMYK":
                    img = img.convert("RGB")
                elif img.mode == "F":
                    raise ValueError(
                        "32-bit float TIFF cannot be stored in PNG (max 16-bit integer)."
                    )

                img.save(dst_path, format="PNG")
                converted += 1
                print(f"[OK] {src_path.name} -> {dst_path} ({img.mode})")
        except Exception as err:
            print(f"[SKIP] {src_path}: {err}")

    print(f"Done. Converted {converted}/{len(files)} file(s).")



#python .\TexutreFormatConvert.py  -i C:\Users\user\CLionProjects\BWRenderer\Resources\Textures\TerrainCollection -o C:\Users\user\CLionProjects\BWRenderer\Resources\Textures\TerrainCollection\Png

def main() -> None:
    print(f"-i <INPUT_PATH> -o <OUTPUT_PATH>")
    parser = argparse.ArgumentParser(description="Convert .tif/.tiff textures to .png.")
    parser.add_argument("-i", "--input-dir", 
                        type=Path, 
                        default="input_dir",
                        help="Folder containing .tif files")
    parser.add_argument(
        "-o", "--output-dir",
        type=Path,
        default=None,
        help="Destination folder (defaults to input_dir)",
    )
    parser.add_argument(
        "-r", "--recursive",
        action="store_true",
        help="Include subfolders and mirror their directory structure",
    )
    args = parser.parse_args()

    out_dir = args.output_dir if args.output_dir is not None else args.input_dir
    convert_tifs_to_png(args.input_dir, out_dir, args.recursive)
    return




if __name__ == "__main__":
    main()