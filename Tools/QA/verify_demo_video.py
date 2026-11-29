# [AI: ChatGPT] 시작 - 합성 시연 영상의 길이·오디오·대표 화면 검증
import json, shutil, subprocess
from pathlib import Path
import cv2, imageio_ffmpeg

cv2.setNumThreads(1)
root=Path(__file__).resolve().parents[2]
folder=root/'Saved/Automation/Review/DemoVideos'
movie=max(folder.glob('EscapeSea_Demo_20*.mp4'),key=lambda p:p.stat().st_mtime)
# OpenCV on this Windows installation requires an ASCII media path.
local=Path.home()/'SeaQA20261128_Resume/VideoCheck'/movie.name
local.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(movie,local)
capture=cv2.VideoCapture(str(local))
assert capture.isOpened(),movie
frames=int(capture.get(cv2.CAP_PROP_FRAME_COUNT));fps=capture.get(cv2.CAP_PROP_FPS)
assert abs(fps-30)<.1 and abs(frames/fps-90)<.15,(frames,fps)
shots=folder/movie.stem;shots.mkdir(exist_ok=True)
for seconds in (5,25,50,75,87):
    capture.set(cv2.CAP_PROP_POS_MSEC,seconds*1000);ok,frame=capture.read()
    assert ok and frame.shape[:2]==(720,1280),seconds
    ok,data=cv2.imencode('.png',frame);assert ok
    data.tofile(str(shots/f'{seconds:02d}s.png'))
capture.release()
audio=subprocess.run([imageio_ffmpeg.get_ffmpeg_exe(),'-nostdin','-loglevel','error','-threads','2','-i',str(movie),'-map','0:a:0','-t','0.1','-threads','2','-f','null','-'],capture_output=True,text=True)
assert audio.returncode==0,audio.stderr
report={'video':str(movie),'frames':frames,'fps':fps,'seconds':round(frames/fps,2),'size_mb':round(movie.stat().st_size/1024**2,1),'audio_decode':True,'representative_frames':str(shots)}
(folder/(movie.stem+'-verified.json')).write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(report,ensure_ascii=False))
# [AI] 끝
