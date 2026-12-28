"""Verify the actual Classic runtime WAVs, cue sheet, captions and optional packaged copy."""
from pathlib import Path
import hashlib
import json
import struct
import sys
import wave
import zipfile

root = Path(__file__).resolve().parents[2]
private = root / "Source/Highwater/Private"
route = (private / "ArtefactRadio.inl").read_text(encoding="utf-8-sig")
hud = (private / "Fieldwork.cpp").read_text(encoding="utf-8-sig")
assert "LureCaption" not in route + hud and ".Caption" not in route
assert "Receiver->Display(RadioOpen?" in hud and ":FString(),RadioOpen?" in hud
assert "CreateSound2D(GetWorld(),Wave,HWSpeech::Volume())" in route
assert "LureSound->SetVolumeMultiplier(HWSpeech::Volume())" in route
sheet = json.loads((root / "Design/ArtefactCues.json").read_text(encoding="utf-8"))
assert sheet["revision"] == 3
cues = sheet["cues"]
rows = (root / "Source/Highwater/Private/ArtefactVoice.inl").read_text(encoding="utf-8").splitlines()
assert len(rows) == len(cues) == 10
package = {}
for i, (row, cue) in enumerate(zip(rows, cues), 1):
    name = f"Artefact{i:02}"
    assert cue["id"] == name and bool(cue["gate"]) == (i == 9)
    start, end, length = (cue[key] for key in ("speech_start_s", "speech_end_s", "duration_s"))
    assert 0 < start < end < length
    assert row == ('{TEXT("%s"), TEXT("%s"), %.5ff, %.3ff, %.3ff},' %
                   (name, cue["caption"], length, start, end))
    assert cue["file"] == f"Resources/Voice/{name}.wav"
    path = root / cue["file"]
    assert 44 <= path.stat().st_size <= 1024 * 1024
    assert hashlib.sha256(path.read_bytes()).hexdigest() == cue["sha256"]
    with wave.open(str(path)) as audio:
        assert audio.getparams()[:3] == (1, 2, 24000)
        frames = audio.getnframes()
        assert frames == round(length * 24000)
        pcm = audio.readframes(frames)
        assert len(pcm) == frames * 2
        peak = max(abs(sample) for sample, in struct.iter_unpack("<h", pcm))
        assert 0 < peak < 32767
    package["Windows/" + cue["file"]] = path
    print(f"{name} speech {start:.3f}-{end:.3f}s full {length:.3f}s source peak {peak}")
if len(sys.argv) > 1:
    with zipfile.ZipFile(sys.argv[1]) as z:
        files = z.namelist()
        assert len(files) == len(set(files))
        assert set(package) == {f for f in files if f.startswith("Windows/Resources/Voice/Artefact")}
        for key, path in package.items():
            assert z.read(key) == path.read_bytes()
        for key in ("Exp33", "Exp34", "Exp35"):
            rel = f"Resources/Voice/{key}.wav"
            assert z.read("Windows/" + rel) == (root / rel).read_bytes()
        print("PASS packaged artefact recordings and existing onboarding audio")
print("PASS ten Rev3 recordings, audio-only routing, shared playback gain, gate and PCM headroom")
