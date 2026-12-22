"""Exercise the exact probe, H.264 and standby commands compiled into SetWall."""
import json
from pathlib import Path
import re
import shlex
import struct
import subprocess as sp
import tempfile
from fractions import Fraction


def command(block, *values):
    strings = re.findall(r'L("(?:[^"\\]|\\.)*")', block)
    template = "".join(json.loads(s) for s in strings)
    return shlex.split(template.replace("%ls", "%s") % values)


def streams(path):
    return json.loads(sp.check_output(["ffprobe", "-v", "error", "-of", "json",
                                       "-show_streams", str(path)]))["streams"]


def make_clip(path, w, h, rate):
    sp.run(["ffmpeg", "-v", "error", "-y", "-f", "lavfi", "-i",
            f"testsrc2=size={w}x{h}:rate={rate}:duration=0.5", "-f", "lavfi", "-i",
            "sine=frequency=220:duration=0.5", "-c:v", "libx264", "-threads", "2",
            "-preset", "ultrafast", "-c:a", "aac", str(path)], check=True)


src = Path(__file__).parent
code = (src / "setwall.cpp").read_text()
probe = code.split("wchar_t probeCommand[]=", 1)[1].split(";", 1)[0]
encode = code.split("wchar_t encodeCommand[]=", 1)[1].split(";", 1)[0]
preview = (src / "preview.h").read_text().split("if(!fmt(command,", 1)[1].split(",ff,file,temp)", 1)[0]
assert "-preset slow -crf 15 -refs 3" in encode and "lanczos+accurate_rnd" in encode
assert "standardEncode" not in code and "add(box.w);add(box.h);add(rate.num);add(rate.den)" in code

with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    video, cached = root / "sample & (sky) 夜.mp4", root / "test capped.mp4"
    still, meta = root / "preview.bmp.part", root / "probe.tmp"
    look = command(probe, "ffprobe", meta, video)
    still_command = command(preview, "ffmpeg", cached, still)
    cases = [
        (3840, 2160, 60, [(1280, 720, 24), (1920, 1080, 24), (2560, 1440, 60), (3840, 2160, 60)]),
        (1920, 1080, 30, [(1920, 1080, 30), (1280, 720, 24)]),
        (1280, 720, 24, [(1280, 720, 24)]),
        (640, 360, 15, [(640, 360, 15)]),
        (1080, 1920, 24, [(1080, 1920, 24)]),
        (1920, 1080, "24000/1001", [(1920, 1080, "24000/1001")]),
        (1280, 720, "30000/1001", [(1280, 720, "30000/1001")]),
        (1280, 720, "60000/1001", [(1280, 720, "60000/1001")]),
        (2560, 1080, 24, [(1920, 1080, 24)]),
    ]
    for w, h, rate, targets in cases:
        make_clip(video, w, h, rate)
        meta.touch()
        sp.run(look, check=True)
        fields = dict(line.split("=", 1) for line in meta.read_text().splitlines() if "=" in line)
        assert (int(fields["width"]), int(fields["height"])) == (w, h)
        assert Fraction(fields["avg_frame_rate"]) == Fraction(rate)
        for bw, bh, fps in targets:
            f = Fraction(fps)
            args = command(encode, "ffmpeg", video, f.numerator, f.denominator, bw, bh, cached)
            sp.run(args, check=True, stderr=sp.DEVNULL)
            v, = streams(cached)
            ow, oh = (1920, 810) if (w, h) == (2560, 1080) else (bw, bh)
            assert (v["width"], v["height"], v["codec_name"], v["pix_fmt"]) == (ow, oh, "h264", "yuv420p")
            assert Fraction(v["avg_frame_rate"]) == f <= Fraction(rate)
            sp.run(still_command, check=True)
            data = still.read_bytes()
            assert data[:2] == b"BM" and struct.unpack_from("<I", data, 10)[0] == 54
            header, sw, sh, planes, bits, compression = struct.unpack_from("<IiiHHI", data, 14)
            assert (header, planes, bits, compression) == (40, 1, 24, 0)
            assert 0 < sw <= min(1920, ow) and 0 < sh <= min(1080, oh)
            assert abs(sw - sh * ow / oh) <= 2
            assert len(data) == 54 + ((sw * 3 + 3) & ~3) * sh <= 6500000
            print(f"PASS {w}x{h} at {rate} -> {ow}x{oh} at {f}, still {sw}x{sh}", flush=True)

    video.write_bytes(b"bad input")
    for cmd in (look, args):
        assert sp.call(cmd, stderr=sp.DEVNULL) != 0
    print("PASS corrupt input rejected")
