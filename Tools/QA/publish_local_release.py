"""검증된 패키지를 기존 로컬 실행 경로와 ZIP에 백업 후 반영한다."""
import hashlib
import json
import shutil
import zipfile
from datetime import datetime
from pathlib import Path

root=Path(__file__).resolve().parents[2]
record=root/'Saved/Automation/Review/Package'
plan=json.loads((record/'plan.json').read_text(encoding='utf-8'))
result=json.loads((record/'result.json').read_text(encoding='utf-8'))
assert result['exit']==0 and not result['stopped_reason'] and result['source_unchanged']
assert set(result['configurations'])=={'Development','Shipping'}
packaged=Path(result['stage'])/'Package/Windows'
release=Path.home()/'EscapeSeaRelease'
assert release.is_dir() and packaged.is_dir()
def sha(path):
    h=hashlib.sha256()
    with path.open('rb') as stream:
        for block in iter(lambda:stream.read(4*1024*1024),b''):h.update(block)
    return h.hexdigest()
for name,expected in plan['source_sha256'].items():assert sha(root/name)==expected,('Source changed',name)
for name,expected in plan['source_sha256'].items():
    if name.startswith('Content/UI/'):assert sha(packaged/'mama'/name)==expected,('Staged UI differs',name)
for configuration in ('development','shipping'):
    checked=json.loads((record/(configuration+'-verified.json')).read_text(encoding='utf-8'))
    assert checked['exit']==0 and not checked['failures'] and checked['user_saves_unchanged']
    assert sha(Path(checked['executable']))==checked['executable_sha256'],configuration
editor=json.loads((record/'editor-verified.json').read_text(encoding='utf-8'))
assert Path(editor['project']).resolve()==root.resolve()
shipping_boot=packaged/'mama-Win64-Shipping.exe'
assert shipping_boot.is_file()
shutil.copy2(shipping_boot,packaged/'mama.exe')
files=[p for p in packaged.rglob('*') if p.is_file() and 'Saved' not in p.relative_to(packaged).parts]
total=sum(p.stat().st_size for p in files)
assert shutil.disk_usage(release).free>total*3,'Not enough space to prepare and validate a complete release'
stamp=datetime.now().strftime('%Y%m%d_%H%M%S_%f')
backup=release/'ReleaseBackups'/stamp
backup.mkdir(parents=True,exist_ok=False)
build=release/'Build/Windows'
extracted=release/'ZipTest'
archive=release/'이스케이프 씨.zip'
build_pending=build.with_name('Windows.pending-'+stamp)
zip_pending=extracted.with_name('ZipTest.pending-'+stamp)
archive_pending=archive.with_name(archive.name+'.pending-'+stamp)
for target in (build,extracted,archive,build_pending,zip_pending,archive_pending,backup):
    assert target.resolve().is_relative_to(release.resolve()),target
    assert not target.is_symlink() and not target.is_junction(),target
shutil.copytree(packaged,build_pending,ignore=shutil.ignore_patterns('Saved'))
important=[p for p in files if p.suffix.lower()=='.exe' or 'Paks' in p.parts or p.relative_to(packaged).as_posix().startswith('mama/Content/UI/')]
expected={p.relative_to(packaged).as_posix():sha(p) for p in important}
version={'version':stamp,'canonical_project':str(root),'default_configuration':'Shipping',
    'source_sha256':plan['source_sha256'],'files_sha256':expected,
    # [AI: ChatGPT] ST-041 terminal cleanup and delayed-input regression
    'features':['ST-066 extended interaction reach, articulated first-person gloves and full-hull repair camera',
        'ST-065 natural first-person wrist angles and pickup reach, removed noninteractive equipment and room props',
        'ST-047 GitHub 2595e95 opening: 46-second VP9 intro before new dive, skip/failure fallback, preserved world pause and single native new action',
        'ST-046 continuous finale: one-shot capture attack, original KR_Grab hold loop, blended release, masked camera cuts and free-ascent ending epilogue',
        'ST-045 GitHub first-person-view d0e851b: C first/third-person, V returns to third-person, action camera return delay, eye-directed flashlight',
        'ST-044 preserve updated diver/monster animations and three cache-ambush species from the current canonical project',
        'ST-043 GitHub UI a096bd3: physical objective/save slate, clock, repair/escape lamps, steering buttons and drone remote; preserve cockpit F departure and ST-042 QTE',
        'ST-042 visibly distinct per-attempt QTE target and speed, green zone, native-phase 30Hz UI; single-pass journal and distance-first landmarks',
        'ST-041 preserve terminal outcome; cancel repair/pursuit/attack/drone state and reject delayed escape inputs',
        'ST-040 body-led Kraken capture with connected arms, sealed socket-mounted panels and immediate first F input',
        'ST-039 align original submarine cabin; E board first-person seat, F depart, A/D steering',
        'ST-038 preserve user layout; checkpoint and drone marker links plus five moved lamp lights',
        'ST-032 Blender service hub, 3.75m save beacon and wider workshop aisles',
        'ST-033 monster-free repair bay with collision-aware exterior detours',
        'ST-034 Kraken visual search drops on flashlight-off or building entry; fixed-position QTE noise remains',
        'ST-035 service-bay drone bench unlocks after submarine power repair',
        'ST-036 swimming and sprint speed increased by 20 percent',
        'ST-037 F8 admin buttons for time, repair missions, items, QTE, drone, status and finale previews',
        'ST-029 underwater idle, clearer swimming cadence and movement cancellation of completed pickup actions',
        'ST-030 brighter wider 60m flashlight and readable diver fill lighting',
        'ST-031 eight additional road oxygen refills and eight batteries, pooled 60-second relocation with saved lifetime',
        'ST-028 measured offscreen pickup presentation and bounded Kraken clearance-query caching',
        'ST-027 GitHub UI 3316a06 (2026-12-01): physical instruments, map, inventory and three ending videos',
        'ST-022 cinematic departure/capture/release with fitted attachments and lit Kraken',
        'ST-023 centered submarine, open south service-bay access and clear aisles',
        'ST-024 ui-deep-sea-horror 79acbcc with real LFS images and bundled Korean fonts',
        'ST-025 visible player flashlight attention and global QTE-failure Kraken investigation',
        'ST-026 per-attempt QTE speed randomized 0.75 to 1.55, constant within each attempt',
        'GitHub original DV_Pickup','Power/hull/drive repair presentation','Gradual oxygen/health/battery recovery inside repair bay',
        'Select recent ten saved points after restart or death; new-game button when no saves exist',
        'Submarine and service markers moved 3.5m farther inside the repair bay',
        'Wall-safe close camera; hide local body within 3m; restore clear orbit',
        'Dark default / original lighting admin setting; wider stronger flashlight',
        'Complete repair berth moved 18m west; isolated tetrapods removed',
        '18m dark / 48m visible player-flashlight sight, 35m sprint / 45m repair hearing, resident pursuit beyond home'],
    'editor_verified':editor,'packaging_seconds':result['seconds']}
version_text=json.dumps(version,ensure_ascii=False,indent=2)
(packaged/'release.json').write_text(version_text,encoding='utf-8')
(build_pending/'release.json').write_text(version_text,encoding='utf-8')
with zipfile.ZipFile(archive_pending,'w',zipfile.ZIP_DEFLATED,compresslevel=1,allowZip64=True) as output:
    for path in build_pending.rglob('*'):
        if path.is_file():output.write(path,path.relative_to(build_pending).as_posix())
with zipfile.ZipFile(archive_pending) as saved:
    assert saved.testzip() is None,'ZIP integrity verification failed'
    zip_pending.mkdir(exist_ok=False)
    for item in saved.infolist():assert (zip_pending/item.filename).resolve().is_relative_to(zip_pending.resolve())
    saved.extractall(zip_pending)
for pending in (build_pending,zip_pending):
    for name,digest in expected.items():assert sha(pending/name)==digest,(pending,name)
    assert (pending/'release.json').read_text(encoding='utf-8')==version_text
def saves(directory):
    return {p.relative_to(directory).as_posix():sha(p) for sub in ('mama/Saved/SaveGames','mama/Saved/Config')
        for p in (directory/sub).rglob('*') if p.is_file()}
before={str(build):saves(build),str(extracted):saves(extracted)}
for previous,pending in ((build,build_pending),(extracted,zip_pending)):
    for sub in ('mama/Saved/SaveGames','mama/Saved/Config'):
        if (previous/sub).is_dir():shutil.copytree(previous/sub,pending/sub,dirs_exist_ok=True)
    assert saves(pending)==before[str(previous)]
for target,pending,old_name in ((build,build_pending,'BuildWindows'),(extracted,zip_pending,'ZipTest'),(archive,archive_pending,'이스케이프 씨.zip')):
    if target.exists():target.rename(backup/old_name)
    try:pending.rename(target)
    except BaseException:
        if (backup/old_name).exists() and not target.exists():(backup/old_name).rename(target)
        raise
for directory in (build,extracted):
    assert saves(directory)==before[str(directory)]
    for name,digest in expected.items():assert sha(directory/name)==digest
receipt={'version':stamp,'build':str(build),'extracted_zip':str(extracted),'zip':str(archive),
    'zip_sha256':sha(archive),'backup':str(backup),'verified_files':len(expected),'user_saves_preserved':True,
    'release_manifest':str(build/'release.json')}
(record/'published.json').write_text(json.dumps(receipt,ensure_ascii=False,indent=2),encoding='utf-8')
print('LOCAL_RELEASE_CHECK PASS '+json.dumps(receipt,ensure_ascii=False),flush=True)
