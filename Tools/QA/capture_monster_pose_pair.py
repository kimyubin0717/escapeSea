# [AI: ChatGPT] 시작 - 원본·수정본의 분리된 읽기 검사
import shutil,subprocess,sys
from pathlib import Path
root=Path(__file__).resolve().parents[2]
out=Path.home()/'SeaQA20261128_Resume/MonsterUnits'
live=root/'Content/IntegratedCity/Monsters';saved=out/'NormalizedForVerification'
assert not saved.exists(),'Pair capture already prepared; inspect instead of overwriting'
species=('DeepSeaEel','Gigantura','BobbitWorm')
def copy_files(source,dest):
    assert dest.resolve().is_relative_to(live.resolve())
    for file in source.rglob('*'):
        if file.is_file():
            target=dest/file.relative_to(source);target.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(file,target)
for name in species:shutil.copytree(live/name,saved/name)
try:
    for name in species:copy_files(out/'Backup'/name,live/name)
    subprocess.run([sys.executable,str(root/'Tools/run_review.py'),'posebefore','final-original-poses'],cwd=root,check=True)
finally:
    for name in species:copy_files(saved/name,live/name)
subprocess.run([sys.executable,str(root/'Tools/run_review.py'),'poseafter','final-normalized-poses'],cwd=root,check=True)
print('POSE_CHECK PASS: original and normalized package sets read; normalized files restored')
# [AI] 끝
