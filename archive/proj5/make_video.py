"""TEMPORARY helper: turn frames from `projects_realtime --record <mode>` into an .mp4.

Usage:
    pip install imageio imageio-ffmpeg     # once (bundles its own ffmpeg)
    python3 tools/make_video.py videos/translation

Frames are captured as fast as the program can save them, each with a
timestamp. This resamples them to a steady 30 fps using those timestamps, so
the video plays back at the same speed the camera actually moved.
"""
import os
import sys

import imageio.v2 as imageio

FPS = 30


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    frame_dir = sys.argv[1].rstrip("/")
    with open(os.path.join(frame_dir, "frames.txt")) as f:
        frames = [(name, int(ms)) for name, ms in (line.split() for line in f if line.strip())]
    if not frames:
        sys.exit("No frames found in " + frame_dir)

    out_path = frame_dir + ".mp4"
    duration_ms = frames[-1][1]
    writer = imageio.get_writer(out_path, fps=FPS, codec="libx264", quality=7,
                                pixelformat="yuv420p", macro_block_size=2)
    i, cached_name, cached_img = 0, None, None
    t = 0.0
    while t <= duration_ms:
        while i + 1 < len(frames) and frames[i + 1][1] <= t:
            i += 1
        name = frames[i][0]
        if name != cached_name:
            cached_img = imageio.imread(os.path.join(frame_dir, name))[:, :, :3]
            cached_name = name
        writer.append_data(cached_img)
        t += 1000.0 / FPS
    writer.close()

    size_mb = os.path.getsize(out_path) / 1e6
    print(f"Wrote {out_path}: {duration_ms / 1000:.1f} s, {size_mb:.1f} MB "
          f"(from {len(frames)} captured frames)")


if __name__ == "__main__":
    main()