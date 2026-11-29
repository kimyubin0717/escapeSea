"""Convert the supplied music for Unreal's embedded browser. Original stays intact."""
from pathlib import Path
import subprocess
import sys
import wave

sys.path.insert(0, str(Path.home()/'.cache/escape-sea-audio-tools'))
import imageio_ffmpeg

project = Path(__file__).resolve().parent.parent
source = Path(sys.argv[1])
output = project/'Content/Audio/EscapeSea/Source/escape-sea-bgm.wav'
output.parent.mkdir(parents=True,exist_ok=True)
result = subprocess.run([
    imageio_ffmpeg.get_ffmpeg_exe(), '-hide_banner', '-nostdin', '-threads', '1',
    '-i', str(source), '-af',
    'loudnorm=I=-20:TP=-2:LRA=11:print_format=json,afade=t=in:d=1.5',
    '-ar', '44100', '-ac', '2', '-c:a', 'pcm_s16le', '-y', str(output),
], capture_output=True, text=True, encoding='utf-8', errors='replace')
print(result.stderr[-2200:])
result.check_returncode()
with wave.open(str(output)) as audio:
    assert audio.getnchannels() == 2 and audio.getsampwidth() == 2
    assert audio.getframerate() == 44100 and audio.getnframes() > 44100
    print(f'Validated stereo WAV: {audio.getnframes()/44100:.1f}s')
