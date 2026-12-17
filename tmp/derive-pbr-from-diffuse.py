"""Derive tangent-space Normal, Roughness, AO, Metallic from a diffuse PNG.

Character atlases (not tileables). Output versioned -vN paths; never overwrite.
"""
from __future__ import annotations

import argparse
from pathlib import Path

import numpy as np
from PIL import Image


def load_rgb(path: Path) -> np.ndarray:
    im = Image.open(path).convert("RGB")
    return np.asarray(im, dtype=np.float32) / 255.0


def luminance(rgb: np.ndarray) -> np.ndarray:
    return 0.2126 * rgb[..., 0] + 0.7152 * rgb[..., 1] + 0.0722 * rgb[..., 2]


def blur_box(gray: np.ndarray, radius: int) -> np.ndarray:
    if radius <= 0:
        return gray
    # Separable box blur via cumulative sums
    pad = radius
    padded = np.pad(gray, pad, mode="edge")
    c = np.cumsum(np.cumsum(padded, axis=0), axis=1)
    h, w = gray.shape
    r = radius
    # inclusive window size
    s = 2 * r + 1
    out = (
        c[s - 1 : s - 1 + h, s - 1 : s - 1 + w]
        - c[0:h, s - 1 : s - 1 + w]
        - c[s - 1 : s - 1 + h, 0:w]
        + c[0:h, 0:w]
    )
    return out / float(s * s)


def make_normal(height: np.ndarray, strength: float) -> np.ndarray:
    # Sobel
    kx = np.array([[-1, 0, 1], [-2, 0, 2], [-1, 0, 1]], dtype=np.float32)
    ky = np.array([[-1, -2, -1], [0, 0, 0], [1, 2, 1]], dtype=np.float32)
    pad = np.pad(height, 1, mode="edge")
    dx = (
        kx[0, 0] * pad[0:-2, 0:-2]
        + kx[0, 1] * pad[0:-2, 1:-1]
        + kx[0, 2] * pad[0:-2, 2:]
        + kx[1, 0] * pad[1:-1, 0:-2]
        + kx[1, 1] * pad[1:-1, 1:-1]
        + kx[1, 2] * pad[1:-1, 2:]
        + kx[2, 0] * pad[2:, 0:-2]
        + kx[2, 1] * pad[2:, 1:-1]
        + kx[2, 2] * pad[2:, 2:]
    )
    dy = (
        ky[0, 0] * pad[0:-2, 0:-2]
        + ky[0, 1] * pad[0:-2, 1:-1]
        + ky[0, 2] * pad[0:-2, 2:]
        + ky[1, 0] * pad[1:-1, 0:-2]
        + ky[1, 1] * pad[1:-1, 1:-1]
        + ky[1, 2] * pad[1:-1, 2:]
        + ky[2, 0] * pad[2:, 0:-2]
        + ky[2, 1] * pad[2:, 1:-1]
        + ky[2, 2] * pad[2:, 2:]
    )
    # OpenGL-style: +X right, +Y up in texture (flip Y for DirectX/UE often uses Y+)
    nx = -dx * strength
    ny = dy * strength
    nz = np.ones_like(height)
    length = np.sqrt(nx * nx + ny * ny + nz * nz)
    nx /= length
    ny /= length
    nz /= length
    out = np.stack([(nx + 1.0) * 0.5, (ny + 1.0) * 0.5, (nz + 1.0) * 0.5], axis=-1)
    return np.clip(out, 0.0, 1.0)


def make_roughness(rgb: np.ndarray, lum: np.ndarray) -> np.ndarray:
    # Local contrast -> micro detail; dark cloth -> rougher; bright metal-ish -> smoother
    blur = blur_box(lum, 8)
    contrast = np.abs(lum - blur)
    rough = 0.55 + 0.35 * (1.0 - lum) + 0.25 * contrast
    # Desaturated bright pixels slightly smoother (buckles / wet leather)
    sat = np.max(rgb, axis=-1) - np.min(rgb, axis=-1)
    bright_desat = np.clip((lum - 0.55) / 0.45, 0.0, 1.0) * np.clip(1.0 - sat * 3.0, 0.0, 1.0)
    rough = rough - 0.25 * bright_desat
    return np.clip(rough, 0.15, 0.95)


def make_ao(lum: np.ndarray) -> np.ndarray:
    soft = blur_box(lum, 16)
    ao = 0.35 + 0.65 * soft
    # Crush darks a bit for crease read
    ao = np.power(np.clip(ao, 0.0, 1.0), 1.15)
    return np.clip(ao, 0.2, 1.0)


def make_metallic(rgb: np.ndarray, lum: np.ndarray) -> np.ndarray:
    # Mostly dielectric. Tiny metal on bright, low-saturation pixels (buckles).
    sat = np.max(rgb, axis=-1) - np.min(rgb, axis=-1)
    metal = np.clip((lum - 0.62) / 0.28, 0.0, 1.0) * np.clip(1.0 - sat * 4.0, 0.0, 1.0)
    metal = np.power(metal, 1.4) * 0.85
    return np.clip(metal, 0.0, 0.9)


def save_rgb(path: Path, arr: np.ndarray) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    u8 = (np.clip(arr, 0.0, 1.0) * 255.0 + 0.5).astype(np.uint8)
    if u8.ndim == 2:
        Image.fromarray(u8, mode="L").save(path)
    else:
        Image.fromarray(u8, mode="RGB").save(path)


def next_version(dir_path: Path, stem: str) -> Path:
    n = 1
    while True:
        p = dir_path / f"{stem}-v{n}.png"
        if not p.exists():
            return p
        n += 1


def derive(diffuse_path: Path, out_dir: Path, strength: float) -> dict[str, str]:
    rgb = load_rgb(diffuse_path)
    lum = luminance(rgb)
    # Slight blur before normal so Hi3D noise doesn't explode
    height = blur_box(lum, 1)
    normal = make_normal(height, strength=strength)
    roughness = make_roughness(rgb, lum)
    ao = make_ao(lum)
    metallic = make_metallic(rgb, lum)

    # Name from T_Foo_D-v1.png -> T_Foo
    name = diffuse_path.stem
    if "_D-" in name:
        base = name.split("_D-")[0]
    elif name.endswith("_D"):
        base = name[:-2]
    else:
        base = name

    paths = {
        "N": next_version(out_dir, f"{base}_N"),
        "R": next_version(out_dir, f"{base}_R"),
        "AO": next_version(out_dir, f"{base}_AO"),
        "M": next_version(out_dir, f"{base}_M"),
    }
    save_rgb(paths["N"], normal)
    save_rgb(paths["R"], roughness)
    save_rgb(paths["AO"], ao)
    save_rgb(paths["M"], metallic)
    return {k: str(v) for k, v in paths.items()}


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("diffuse", type=Path)
    parser.add_argument("--out-dir", type=Path, default=Path("imports/textures"))
    parser.add_argument("--strength", type=float, default=2.5)
    args = parser.parse_args()
    if not args.diffuse.is_file():
        raise FileNotFoundError(f"Missing diffuse: {args.diffuse}")
    written = derive(args.diffuse, args.out_dir, args.strength)
    for k, p in written.items():
        print(f"{k}={p}")


if __name__ == "__main__":
    main()
