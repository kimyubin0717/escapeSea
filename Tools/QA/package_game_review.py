"""Build only the current game map in an ASCII staging folder under the CPU guard."""
import json
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time

sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from review_cpu import launch_review,guard_failure

root=Path(__file__).resolve().parents[2]
stage=Path.home()/'MamaCityBlender/PackageBuild'
record=root/'Saved/Automation/Review/Package'
record.mkdir(parents=True,exist_ok=True)
marker=stage/'AGENTS.md'
assert str(stage).isascii() and stage.parent==Path.home()/'MamaCityBlender'
def source_fingerprints():
    files=list((root/'Source/mama').rglob('*.cpp'))+list((root/'Source/mama').rglob('*.h'))
    files+=list((root/'Source').glob('*.cs'))+list((root/'Source/mama').glob('*.cs'))+list((root/'Config').glob('*.ini'))
    files += [p for p in (root/'Content/UI').rglob('*') if p.is_file()]
    files += [root/'mama.uproject',root/'Content/IntegratedCity/Player/Meshes/SK_Diver_Anim_Armature_DV_Pickup.uasset',
        root/'Content/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2.umap']
    files += list((root/'Content/IntegratedCity/ServiceHubFinal').glob('*.uasset'))
    files += list((root/'Content/IntegratedCity/Player/FirstPerson').glob('FP_*.uasset'))
    files += list((root/'Content/IntegratedCity/Player/FirstPerson/Articulated').glob('*.uasset'))
    files += [root/'Content/IntegratedCity/RepairBay/Materials/M_KrakenGripSkin_001.uasset']
    return {p.relative_to(root).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in files}
if '--prepare' in sys.argv:
    assert not stage.exists() or marker.is_file(),'Unowned package staging folder'
    stage.mkdir(exist_ok=True)
    marker.write_text('Generated packaging snapshot. Do not analyze or edit code here. Canonical project: '+str(root)+'\nContent is a junction to the canonical assets; do not traverse it for context.\n',encoding='utf-8')
    shutil.copy2(root/'mama.uproject',stage/'mama.uproject')
    for part in ('Source','Config'):
        shutil.copytree(root/part,stage/part,dirs_exist_ok=True,ignore=shutil.ignore_patterns('SourceArt'))
    binary=stage/'Binaries/Win64';binary.mkdir(parents=True,exist_ok=True)
    built=root/'Binaries/Win64'
    manifest=json.loads((built/'UnrealEditor.modules').read_text(encoding='utf-8-sig'))
    for name in ('UnrealEditor.modules',manifest['Modules']['mama'],'mamaEditor.target'):
        shutil.copy2(built/name,binary/name)
    (record/'plan.json').write_text(json.dumps(dict(project=str(root),stage=str(stage),content_target=str(root/'Content'),source_sha256=source_fingerprints()),indent=2),encoding='utf-8')
    print('PACKAGE_PREPARE PASS; canonical source and assets unchanged')
    raise SystemExit(0)

assert marker.is_file() and (stage/'Content').is_junction()
assert (stage/'Content').resolve()==(root/'Content').resolve()
plan=json.loads((record/'plan.json').read_text(encoding='utf-8'))
assert plan['source_sha256']==source_fingerprints(),'Source changed after package preparation'
command=[r'C:/Program Files/Epic Games/UE_5.7/Engine/Build/BatchFiles/RunUAT.bat','BuildCookRun',
         '-project='+str(stage/'mama.uproject'),'-noP4','-platform=Win64','-clientconfig=Development+Shipping',
         '-build','-cook','-stage','-pak','-archive','-archivedirectory='+str(stage/'Package'),
         '-skipbuildeditor','-unattended','-utf8output','-UbtArgs=-NoUBA -NoUBTMakefiles -MaxParallelActions=2',
         '-MapsToCook=/Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2']
started=time.monotonic();stopped='';samples=[]
with (record/'build.log').open('w',encoding='utf-8') as output:
    process,budget=launch_review(command,stdout=output,stderr=subprocess.STDOUT,creationflags=subprocess.BELOW_NORMAL_PRIORITY_CLASS)
    previous=process.review_job.stats();last=time.monotonic()
    try:
        while process.poll() is None:
            try:process.wait(timeout=1)
            except subprocess.TimeoutExpired:pass
            now=time.monotonic();stats=process.review_job.stats()
            cpu=100*(stats['total_cpu_seconds']-previous['total_cpu_seconds'])/max(.01,now-last)/(os.cpu_count() or 1)
            samples.append(dict(seconds=now-started,cpu_percent=cpu,**stats))
            previous=stats;last=now
            stopped=guard_failure(stats['configured_affinity_mask'],budget['affinity_mask'],cpu,budget['job_cpu_hard_cap_percent'])
            if stopped or now-started>1800:
                stopped=stopped or 'Packaging exceeded the bounded 30-minute review'
                process.review_job.close();process.wait(timeout=15);break
    except BaseException:
        process.review_job.close();process.wait(timeout=15);raise
unchanged=plan['source_sha256']==source_fingerprints()
# UAT archives keep deleted loose files from earlier releases.
if process.returncode==0 and not stopped and unchanged:
    archived_ui=stage/'Package/Windows/mama/Content/UI'
    for path in archived_ui.rglob('*'):
        if path.is_file() and not (root/'Content/UI'/path.relative_to(archived_ui)).is_file():
            assert path.resolve().is_relative_to(archived_ui.resolve())
            path.unlink()

report=dict(exit=process.returncode,seconds=time.monotonic()-started,cpu_budget=budget,stopped_reason=stopped,stage=str(stage),configurations=['Development','Shipping'],source_unchanged=unchanged,samples=samples)
(record/'result.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print(json.dumps({k:v for k,v in report.items() if k!='samples'}))
raise SystemExit(0 if process.returncode==0 and not stopped and unchanged else 1)
