# [AI: ChatGPT] 시작 - 종합 검수 실행·저장 격리
"""Run one bounded check at a time; never use the player's save slots."""
import hashlib
import json
import re
import subprocess
import sys
import time
import os
import shutil
from datetime import datetime
from pathlib import Path
from review_cpu import launch_review, cpu_seconds, current_mask, guard_failure, budget_mask

root = Path(__file__).resolve().parents[1]
record = root / 'Saved/Automation/Review'
record.mkdir(parents=True, exist_ok=True)
engine = Path('C:/Program Files/Epic Games/UE_5.7/Engine/Binaries/Win64/UnrealEditor.exe')
mode = sys.argv[1]
label = sys.argv[2] if len(sys.argv)>2 else mode
if not re.fullmatch(r'[A-Za-z0-9_-]+',label):raise SystemExit('Invalid result label')
package = '--package' in sys.argv
shipping = '--shipping' in sys.argv
package_root=Path.home()/('EscapeSeaRelease/Build/Windows' if '--release' in sys.argv else 'MamaCityBlender/PackageBuild/Package/Windows')
package_exe = package_root/'mama/Binaries/Win64'/('mama-Win64-Shipping.exe' if shipping else 'mama.exe')
package_userdir=Path.home()/'MamaCityBlender/PackageReview'/label
if shipping and (not package or mode not in ('pickupreview','repairsense','consistency','fpfilm')):raise SystemExit('Shipping checks require a supported JSON review mode')
if '--release' in sys.argv and not package:raise SystemExit('--release requires --package')
if package:
    if mode not in ('input','presentation','checkpoint','escape','balance','pickupreview','repairsense','consistency','fpfilm'):
        raise SystemExit('Unsupported package check')
    if not package_exe.is_file():raise SystemExit('Build the package before running package checks')
if '--sync-pso' in sys.argv and not package:raise SystemExit('--sync-pso is a package diagnostic only')
flags = {'movement':'AbyssMovementCheck', 'harbor':'', 'input':'AbyssInputCheck',
         'exploration':'AbyssExplorationCheck', 'visual':'AbyssExplorationCheck',
         'audit':'AbyssAuditCheck', 'lobby':'AbyssLobbyCheck', 'balance':'AbyssBalanceCheck',
         'checkpoint':'AbyssCheckpointCheck', 'experience':'AbyssExperienceCheck',
         'drone':'AbyssDroneCheck', 'presentation':'AbyssPresentationCheck', 'escape':'AbyssEscapeCheck', 'census':'AbyssCensusCheck', 'route':'AbyssRouteReview', 'unit':'', 'manual':'', 'material':'', 'materialverify':''}
flags.update({'monsterplan':'','monsterapply':'','monsterretry':'','posebefore':'','poseafter':'','gpuunits':'','gpuframes':'','gpubatchtest':'','compose':'','mediatools':''})
flags['videocheck']=''
flags['rigreview']='AbyssRigRecheck'
flags['riggpu']=''
flags['pickupreview']='AbyssRigRecheck'
flags['pickupgpu']=''
flags['divermotion']='AbyssRigRecheck'
flags['divermotiongpu']=''
flags['layoutaudit']=''
flags['layoutapply']=''
flags['layoutverify']=''
flags['layoutroof']=''
flags['lightprune']=''
flags['v4plan']=''
flags['v4apply']=''
flags['v4motion']='AbyssRigRecheck'
flags['v4motiongpu']=''
flags['v4verify']=''
flags['v4compare']=''
flags['layoutvisual']='AbyssCensusCheck'
flags.update({'baylightapply':'','baylightverify':'','bayvisual':'AbyssCensusCheck','propsvisual':'AbyssCensusCheck'})
flags.update({'patrolreview':'AbyssRigRecheck','patrolgpu':''})
flags['wreckaccess']=''
flags['caveclearance']=''
flags['caveprobe']='AbyssRigRecheck'
flags['pickupinspect']=''
flags['pickupaxis']=''
flags['editorverify']=''
flags['repairinspect']=''
flags['releasepublish']=''
flags['repairsense']='AbyssRepairSenseReview'
flags['systemlinks']=''
flags['comfortlayout']=''
flags['comfortapply']=''
flags['bayinset']=''
flags['finalbayinspect']=''
flags['finalbayapply']=''
flags['servicehubapply']=''
flags['servicehubinspect']=''
flags['servicehubfix']=''
flags['servicehubmaterial']=''
flags['servicehubmaterialfix']=''
flags['servicehubglow']=''
flags['cockpitalign']=''
flags['escapearms']=''
flags['toneinspect']=''
flags['substageapply']=''
flags['toneapply']=''
flags['labelfont']=''
flags['departprobe']=''
flags['bayaudit']=''
flags['bayexpand']=''
flags['interiorkit']=''
flags['mataudit']=''
flags['matinspect']=''
flags['mapinspect']=''
flags['propsimport']=''
flags['bayfix']=''
flags['weathering']=''
flags['fpimport']=''
flags['fpfilm']='AbyssCensusCheck'
flags['bayprobe']=''
flags['consistency']='AbyssConsistencyCheck'
if mode not in flags:
    raise SystemExit('Unknown review mode')
def user_saves():
    folders = [root/'Saved/SaveGames']
    if package:
        folders += [package_exe.parents[2]/'Saved/SaveGames',Path(os.environ['LOCALAPPDATA'])/'mama/Saved/SaveGames']
    return {str(p):hashlib.sha256(p.read_bytes()).hexdigest()
            for folder in folders for p in folder.rglob('*') if p.is_file()}
before = user_saves()
log = record / (label + '.log')
args = [str(engine), (root/'mama.uproject').as_posix(), '-game', '-AbyssSmokeTest', '-AbyssReviewCheck',
        '-unattended', '-nosound', '-onethread', '-ExecCmds=t.MaxFPS 30', '-abslog='+log.as_posix()]
if flags[mode]: args.append('-'+flags[mode])
if mode in ('visual','manual','census','route','demo','rigreview','pickupreview','divermotion','layoutvisual','v4motion','bayvisual','propsvisual','repairsense'):
    args.remove('-onethread');args.remove('-ExecCmds=t.MaxFPS 30')
    args += ['-ExecCmds=t.MaxFPS 60',
             '-AbyssProfile','-windowed','-ResX=1280','-ResY=720']
    if mode in ('visual','census','route','demo','rigreview','pickupreview','divermotion','layoutvisual','v4motion','bayvisual','propsvisual','repairsense'):
        args.append('-RenderOffscreen')
        if mode in ('census','route','demo','rigreview','pickupreview','divermotion','layoutvisual','v4motion','bayvisual','propsvisual','repairsense'):args.remove('-AbyssSmokeTest')
    else:
        args.remove('-AbyssSmokeTest');args.remove('-unattended');args.remove('-nosound')
else: args.append('-nullrhi')
if '--cef-debug' in sys.argv and not package:args.append('-cefdebug=9333')
if mode=='manual' and '--background' in sys.argv:args+=['-RenderOffscreen','-unattended','-nosound']
if mode=='repairsense' and '--servicehub' in sys.argv:args.append('-AbyssServiceHubReview')
if mode=='repairsense' and '--shots-only' in sys.argv:args.append('-AbyssFinaleShots')
if mode=='repairsense' and '--threat' in sys.argv:args.append('-AbyssThreatReview')
if mode=='repairsense' and '--optimization' in sys.argv:args.append('-AbyssOptimizationReview')
if mode=='repairsense' and '--diver-comfort' in sys.argv:args.append('-AbyssDiverComfortReview')
if mode=='repairsense' and '--finale' in sys.argv:args.append('-AbyssFinaleReview')
if mode=='repairsense' and '--film' in sys.argv:args.append('-AbyssFinaleFilm')
if mode=='pickupreview':
    args.append('-AbyssPickupReview')
    if '--small' in sys.argv:args=[a.replace('-ResX=1280','-ResX=1024').replace('-ResY=720','-ResY=576') for a in args]
if mode=='divermotion':args.append('-AbyssDiverMotionReview')
if mode=='layoutvisual':args.append('-AbyssStreetLayoutReview')
if mode=='bayvisual':args+=['-AbyssStreetLayoutReview','-AbyssBayLightReview']
if mode=='propsvisual':args+=['-AbyssStreetLayoutReview','-AbyssPropsReview']
if mode=='fpfilm':
    args=[a for a in args if a not in ('-nullrhi','-onethread','-AbyssSmokeTest','-ExecCmds=t.MaxFPS 30')]
    args+=['-AbyssFPFilm','-RenderOffscreen','-windowed','-ResX=1280','-ResY=720','-ExecCmds=t.MaxFPS 60']
if mode=='v4motion':args.append('-AbyssDiverV4Review')
if mode=='caveprobe':args+=['-AbyssPatrolReview','-AbyssPatrolCaveOnly','-AbyssCaveProbeOnly']
if mode in ('manual','input') and '--held-input' in sys.argv:args.append('-AbyssManualHeldInput')
if mode=='route' and '--resume' in sys.argv:args.append('-AbyssRouteResume')
if mode=='patrolreview':
    args=[a for a in args if a not in ('-nullrhi','-onethread','-AbyssSmokeTest','-ExecCmds=t.MaxFPS 30')]
    args+=['-AbyssPatrolReview','-RenderOffscreen','-AbyssProfile','-windowed','-ResX=1280','-ResY=720','-ExecCmds=t.MaxFPS 60']
    if '--cave-only' in sys.argv:args.append('-AbyssPatrolCaveOnly')
if mode in ('layoutaudit','layoutapply','layoutverify','layoutroof','lightprune','v4plan','v4apply','v4verify','baylightapply','baylightverify','caveclearance','wreckaccess','pickupinspect','pickupaxis','editorverify','repairinspect','systemlinks','comfortlayout','comfortapply','bayinset','finalbayinspect','finalbayapply','servicehubapply','servicehubinspect','servicehubfix','servicehubmaterial','servicehubmaterialfix','servicehubglow','cockpitalign','escapearms','toneinspect','substageapply','toneapply','labelfont','departprobe','bayaudit','bayexpand','interiorkit','mataudit','matinspect','weathering','mapinspect','propsimport','bayfix','fpimport','bayprobe'):
    args.remove('-game');args.remove('-AbyssSmokeTest')
    script='Tools/IntegratedCity/fix_street_layout.py' if mode=='layoutapply' else 'Tools/QA/audit_street_layout.py'
    if mode=='layoutroof':script='Tools/IntegratedCity/fix_bay_roof_join.py'
    if mode=='lightprune':script='Tools/IntegratedCity/prune_obsolete_lights.py'
    if mode=='v4plan':script='Tools/QA/plan_diver_v4_import.py'
    if mode=='v4apply':script='Tools/Presentation/apply_diver_v4.py'
    if mode=='v4verify':script='Tools/QA/verify_diver_v4_assets.py'
    if mode in ('baylightapply','baylightverify'):script='Tools/IntegratedCity/fix_bay_lighting.py'
    if mode=='caveclearance':script='Tools/IntegratedCity/fix_cave_patrol_clearance.py'
    if mode=='wreckaccess':script='Tools/IntegratedCity/fix_wreck_cache_access.py'
    if mode=='pickupinspect':script='Tools/QA/inspect_pickup_connections.py'
    if mode=='pickupaxis':script='Tools/Presentation/fix_pickup_knee_axis.py'
    if mode=='editorverify':script='Tools/IntegratedCity/verify_user_layout_markers.py' if '--layout-sync' in sys.argv else 'Tools/QA/verify_release_editor.py'
    if mode=='repairinspect':script='Tools/QA/inspect_repair_presentation.py'
    if mode=='systemlinks':script='Tools/QA/inspect_system_links.py'
    if mode=='comfortlayout':script='Tools/QA/inspect_comfort_layout.py'
    if mode=='comfortapply':script='Tools/IntegratedCity/fix_comfort_layout.py'
    if mode=='bayinset':script='Tools/IntegratedCity/inset_submarine.py'
    if mode=='finalbayinspect':script='Tools/QA/inspect_final_bay.py'
    if mode=='finalbayapply':script='Tools/IntegratedCity/open_service_bay.py'
    if mode=='escapearms':script='Tools/IntegratedCity/enable_escape_arm_material.py'
    # 전체 톤 통일(ST-049) 읽기 전용 조사. 적용 모드는 HANDOFF_CODEX_20261208.md 계획대로 추가한다.
    if mode=='toneinspect':script='Tools/QA/inspect_tone.py'
    if mode=='substageapply':script='Tools/IntegratedCity/apply_sub_stage_models.py'
    if mode=='toneapply':script='Tools/IntegratedCity/apply_tone.py'
    if mode=='labelfont':script='Tools/IntegratedCity/make_label_font.py'
    if mode=='departprobe':script='Tools/QA/probe_departure_path.py'
    if mode=='bayaudit':script='Tools/QA/audit_bay_surroundings.py'
    if mode=='bayexpand':script='Tools/QA/apply_bay_expand.py'
    if mode=='interiorkit':script='Tools/IntegratedCity/apply_interior_kit.py'
    if mode=='mataudit':script='Tools/QA/audit_materials.py'
    if mode=='matinspect':script='Tools/QA/inspect_material_inputs.py'
    if mode=='weathering':script='Tools/IntegratedCity/apply_weathering.py'
    if mode=='mapinspect':script='Tools/QA/inspect_map_sites.py'
    if mode=='propsimport':script='Tools/IntegratedCity/apply_props.py'
    if mode=='bayfix':script='Tools/QA/apply_bay_fix.py'
    if mode=='fpimport':script='Tools/Presentation/import_diver_fp_actions.py'
    if mode=='bayprobe':script='Tools/QA/probe_bay_openings.py'
    if mode=='cockpitalign':script='Tools/IntegratedCity/align_cockpit.py'
    if mode=='servicehubglow':script=root/'Tools/IntegratedCity/light_service_hub_signs.py'
    if mode=='servicehubmaterialfix':script=root/'Tools/IntegratedCity/fix_service_hub_materials.py'
    if mode=='servicehubmaterial':script=root/'Tools/IntegratedCity/inspect_service_hub_materials.py'
    if mode=='servicehubfix':script=root/'Tools/IntegratedCity/fix_service_hub_layout.py'
    if mode=='servicehubinspect':script=root/'Tools/IntegratedCity/service_hub_inspect.py'
    if mode=='servicehubapply':script='Tools/IntegratedCity/apply_service_hub.py'
    args += ['-run=pythonscript','-script='+(root/script).as_posix()]
    if mode=='layoutverify':args.append('-AbyssLayoutAfter')
    if mode=='baylightverify':args.append('-AbyssBayLightVerify')
if mode=='unit':
    args.remove('-game');args.remove('-AbyssSmokeTest');args.remove('-ExecCmds=t.MaxFPS 30')
    args += ['-ExecCmds=Automation RunTests Abyss','-TestExit=Automation Test Queue Empty',
             '-ReportExportPath='+(record/'UnitReport').as_posix()]
if mode in ('material','materialverify'):
    args.remove('-game');args.remove('-AbyssSmokeTest')
    args += ['-run=pythonscript','-script='+(root/'Tools/Presentation/fix_bobbit_usage.py').as_posix()]
    if mode=='materialverify':args.append('-AbyssMaterialVerify')
if mode in ('monsterplan','monsterapply','monsterretry'):
    args.remove('-game');args.remove('-AbyssSmokeTest')
    args += ['-run=pythonscript','-script='+(root/'Tools/Presentation/fix_monster_units.py').as_posix()]
    if mode=='monsterplan':args.append('-AbyssMonsterDry')
    if mode=='monsterretry':args.append('-AbyssMonsterRetry')
if mode in ('posebefore','poseafter'):
    args.remove('-game');args.remove('-AbyssSmokeTest')
    args += ['-run=pythonscript','-script='+(root/'Tools/Presentation/inspect_monster_pose.py').as_posix()]
    if mode=='posebefore':args.append('-AbyssPoseBefore')
if mode in ('gpuunits','gpuframes','gpubatchtest','compose','videocheck','riggpu','pickupgpu','divermotiongpu','v4motiongpu'):
    python=Path('C:/Users/pkt10/venvs/cuda/Scripts/python.exe')
    script='Tools/QA/gpu_runtime_rig_recheck.py' if mode=='v4motiongpu' else {'gpuunits':'Tools/QA/gpu_unit_verify.py','gpuframes':'Tools/QA/gpu_frame_qa.py','gpubatchtest':'Tools/QA/test_gpu_frame_batch.py','compose':'Tools/Presentation/compose_demo_reel.py','videocheck':'Tools/QA/verify_demo_video.py','riggpu':'Tools/QA/gpu_runtime_rig_recheck.py','pickupgpu':'Tools/QA/gpu_runtime_rig_recheck.py','divermotiongpu':'Tools/QA/gpu_runtime_rig_recheck.py'}[mode]
    args=[str(python),str(root/script)]
    if mode=='gpuframes':args += [str(record/'Demo/frames'),str(record/'Demo/marks.json')]
    if mode=='compose':args.append('--with-repair')
    if mode=='pickupgpu':args.append(str(record/'PickupQTEReview'))
    if mode=='divermotiongpu':args.append(str(record/'DiverMotionReview'))
    if mode=='v4motiongpu':args.append(str(record/'DiverV4/Runtime'))
if mode=='mediatools':args=['C:/Users/pkt10/venvs/cuda/Scripts/python.exe','-m','pip','install','--disable-pip-version-check','--no-input','imageio-ffmpeg']
if mode=='v4compare':args=['C:/Users/pkt10/venvs/cuda/Scripts/python.exe',str(root/'Tools/QA/compare_diver_v4_source.py')]
if mode=='patrolgpu':args=['C:/Users/pkt10/venvs/cuda/Scripts/python.exe',str(root/'Tools/QA/gpu_runtime_rig_recheck.py'),str(record/('PatrolCaveReview' if '--cave-only' in sys.argv else 'PatrolReview'))]
if mode=='releasepublish':args=[sys.executable,str(root/'Tools/QA/publish_local_release.py')]
if package:
    args=[str(package_exe)]+[a for a in args[2:] if a not in ('-nullrhi','-onethread','-ExecCmds=t.MaxFPS 30')]
    args+=['-RenderOffscreen','-windowed','-ResX=1280','-ResY=720','-ExecCmds=t.MaxFPS 60','-UserDir='+package_userdir.as_posix()+'/']
    if '--sync-pso' in sys.argv:
        args.append('-ini:Engine:[SystemSettings]:r.AsyncPipelineCompile=0')
    if '--cef-debug' in sys.argv:args.append('-cefdebug=9333')
    if '--logic-only' in sys.argv:
        if mode not in ('balance','presentation','checkpoint','escape','consistency'):raise SystemExit('Logic-only mode is not valid for a visual/input check')
        args.append('-nullrhi')
    assert '-AbyssReviewCheck' in args
# [AI: ChatGPT] 시작 - 명시적 검수 화면/상한과 디버그 표시
if '--fhd' in sys.argv:
    args=[a.replace('-ResX=1280','-ResX=1920').replace('-ResY=720','-ResY=1080') for a in args]
    args.append('-ForceRes')
if '--fps144' in sys.argv:
    args=[a.replace('t.MaxFPS 60','t.MaxFPS 144').replace('t.MaxFPS 30','t.MaxFPS 144') for a in args]
if '--consistency-debug' in sys.argv:args.append('-AbyssConsistencyDebug')
if '--lifecycle' in sys.argv:args.append('-AbyssConsistencyLifecycle')
# [AI] 끝
started=time.time()
mask=budget_mask(current_mask())
if args[0] in (str(engine),str(package_exe)) and mask==(1<<mask.bit_count())-1:
    # UE must know about the process limit so its workers do not request wider thread masks.
    args.append('-processaffinity='+str(mask.bit_count()))
with (record/(label+'-console.log')).open('w', encoding='utf-8') as out:
    process, cpu_budget = launch_review(args, stdout=out, stderr=subprocess.STDOUT,
        creationflags=subprocess.CREATE_NO_WINDOW|subprocess.BELOW_NORMAL_PRIORITY_CLASS)
    (record/'active.json').write_text(json.dumps({'pid':process.pid,'mode':mode,'cpu_budget':cpu_budget}),encoding='utf-8')
    job=process.review_job;samples=[];last_cpu=cpu_seconds(process)
    job_stats=job.stats();last_job_cpu=job_stats['total_cpu_seconds'];last_time=time.monotonic();stopped=''
    try:
        while process.poll() is None:
            try:process.wait(timeout=.5)
            except subprocess.TimeoutExpired:pass
            cpu=cpu_seconds(process);job_stats=job.stats();now=time.monotonic()
            denominator=(now-last_time)*(os.cpu_count() or 1)
            tree_percent=max(0,(job_stats['total_cpu_seconds']-last_job_cpu)*100/denominator)
            mask=current_mask(int(process._handle)) if process.poll() is None else cpu_budget['affinity_mask']
            samples.append({'seconds':time.time()-started,'unreal_cpu_percent_of_machine':max(0,(cpu-last_cpu)*100/denominator),
                            'tree_cpu_percent_of_machine':tree_percent,'actual_affinity_mask':mask,
                            'active_processes':job_stats['active_processes']})
            last_time,last_cpu,last_job_cpu=now,cpu,job_stats['total_cpu_seconds']
            stopped=guard_failure(mask,cpu_budget['affinity_mask'],tree_percent,cpu_budget['job_cpu_hard_cap_percent'])
            if time.time()-started>(3000 if mode=='demo' else 900 if mode=='route' else 600 if mode in ('manual','compose','gpuframes','releasepublish') else 360 if mode=='census' else 240 if mode=='patrolreview' else 180):stopped='Review timeout'
            if stopped:
                job.close();process.wait(timeout=5);break
        code=process.returncode
    finally:job.close()
text = log.read_text(encoding='utf-8', errors='replace') if log.exists() else ''
failures = [line for line in text.splitlines() if re.search(r'\b\w+_(?:TEST|CHECK) FAIL(?:ED)?\b|Fatal error',line)]
if package:
    failures += [line for line in text.splitlines() if 'LogWebBrowser: Error:' in line or 'Ensure condition failed:' in line]
    if mode=='input' and not ('ABYSS_UI_CONNECTED:' in text and 'ABYSS_LOADING_COMPLETE:' in text):
        failures.append('Packaged HTML bridge did not complete startup')
if stopped:failures.append(stopped)
if code and not failures:failures.append('Process exit code '+str(code)+'; inspect console/log for the exception')
passes = sum(bool(re.search(r'\b\w+_(?:TEST|CHECK) PASS(?:[: ]|$)',line)) for line in text.splitlines())
if mode in ('gpuunits','gpuframes','gpubatchtest','compose','mediatools','videocheck','riggpu','pickupgpu','divermotiongpu','v4motiongpu','v4compare','patrolgpu','releasepublish'):
    passes=int(code==0)
if mode=='pickupreview' and not shipping and 'QTE_LAYOUT_CHECK PASS' not in text:failures.append('Missing actual CEF QTE layout verification')
if package and mode=='pickupreview':
    runtime=package_userdir/'Saved/Automation/Review/PickupQTEReview/runtime.json'
    if not runtime.is_file() or runtime.stat().st_mtime<started:failures.append('Missing fresh packaged pickup evidence')
    else:
        pickup=json.loads(runtime.read_text(encoding='utf-8'))
        checked=[s for s in pickup['samples'] if 'pickup_uses_github_original' in s]
        if pickup['failures'] or pickup['pickups']!=3 or not checked or not all(s['pickup_uses_github_original'] for s in checked):
            failures.append('Packaged original pickup or floor check failed')
        elif shipping:passes+=1
if mode=='repairsense':
    evidence=(package_userdir/'Saved/Automation/Review' if package else record)/('ServiceHubReview/runtime.json' if '--servicehub' in sys.argv else 'DiverComfortReview/runtime.json' if '--diver-comfort' in sys.argv else 'OptimizationReview/runtime.json' if '--optimization' in sys.argv else 'ThreatReview/runtime.json' if '--threat' in sys.argv else 'FinaleReview/runtime.json' if '--finale' in sys.argv else 'RepairSenseReview/runtime.json')
    if not evidence.is_file() or evidence.stat().st_mtime<started:failures.append('Missing fresh repair/air/sense evidence')
    else:
        review=json.loads(evidence.read_text(encoding='utf-8'))
        if '--servicehub' in sys.argv:valid=review['failures']==0 and len(review['checks'])>=30
        elif '--diver-comfort' in sys.argv:valid=review['failures']==0 and len(review['checks'])>=25
        elif '--optimization' in sys.argv:valid=review['failures']==0 and len(review['checks'])>=11
        elif '--threat' in sys.argv:valid=review['failures']==0 and len(review['checks'])>=12
        elif '--finale' in sys.argv:valid=review['failures']==0 and len(review['checks'])>=(10 if '--shots-only' in sys.argv else 12)
        else:
            rows=review['stages'];valid=len(rows)==4 and review['e_presses']==3 and review['failures']==0
            valid=valid and all(row.get('stage')==i and row.get('power_light')==(i>=1) and row.get('drive_light')==(i>=3) for i,row in enumerate(rows))
        if not valid:failures.append('Repair stages, bay oxygen or actual resident chase failed')
        elif shipping:passes+=1
if mode=='fpfilm':
    folder=(package_userdir/'Saved/Automation/Review' if package else record)/'FirstPersonFilm'
    evidence=folder/'runtime.json'
    if not evidence.is_file() or evidence.stat().st_mtime<started:
        failures.append('Missing fresh first-person film')
    else:
        film=json.loads(evidence.read_text(encoding='utf-8'))
        frames=film['film_frames']
        if (film['failures'] or film['gear_pickups']!=2 or film['clips']!=7
                or film.get('lamp_forward_min',-1)<.3
                or {row['phase'] for row in frames}!=set(range(1,8))
                or any(not (folder/row['file']).is_file() for row in frames)):
            failures.append('Gear pickup or first-person film check failed')
        elif shipping:passes+=1
if mode=='consistency':
    consistency_file=(package_userdir/'Saved/Automation/Review' if package else record)/'Consistency20261203/runtime.json'
    if not consistency_file.is_file() or consistency_file.stat().st_mtime<started:failures.append('Missing fresh consistency evidence')
    else:
        consistency=json.loads(consistency_file.read_text(encoding='utf-8'))
        if consistency['failures'] or consistency['checks']<40:failures.append('Consistency assertions failed')
        elif shipping:passes+=consistency['checks']
if mode=='unit':
    passes=text.count('Test Completed. Result={Success}')
    failures += [line for line in text.splitlines() if 'Test Completed. Result={Fail}' in line]
    if passes<3:failures.append('Expected Abyss Conditions, Experience and Inventory unit suites')
unchanged = before == user_saves()
if mode=='visual':
    for name in ['Intro','Bank_Exterior','Bank_Interior','Cave','Shipwreck','Seabed_Edge',
                 'Darkness','Disorientation','Hyperventilation','Cold','Recovery']:
        shot=root/'Saved/Screenshots'/('Exploration_'+name+'.png')
        if not shot.is_file() or shot.stat().st_mtime<started:
            failures.append('Missing fresh screenshot: '+name)
report = {'mode':mode,'label':label,'exit':code,'passes':passes,'failures':failures,
          'user_saves_unchanged':unchanged,'log':str(log),'cpu_budget':cpu_budget,'started_unix':started}
report['executable']=args[0]
report['packaged']=package
report['resolution_requested']=[1920,1080] if '--fhd' in sys.argv else [1280,720]
report['fps_cap_requested']=144 if '--fps144' in sys.argv else 60
report['debug_overlay']='--consistency-debug' in sys.argv
report['renderer']='NullRHI' if '-nullrhi' in args else 'default'
if package:
    report['configuration']='Shipping' if shipping else 'Development'
    report['package_userdir']=str(package_userdir)
    report['synchronous_pso_diagnostic']='--sync-pso' in sys.argv
    report['ui_connected']=None if shipping else 'ABYSS_UI_CONNECTED:' in text
    report['loading_complete']=(mode in ('pickupreview','repairsense','fpfilm') and passes>0 and not failures) if shipping else 'ABYSS_LOADING_COMPLETE:' in text
    report['ui_connection_evidence']='pickup JSON after startup gate' if shipping else 'CEF log'
profile_record=package_userdir/'Saved/Automation/Review' if package else record
report['frame_metrics'] = str(profile_record/('Perf-'+str(process.pid)+'.jsonl')) if mode in ('visual','manual','census','route','demo','rigreview','pickupreview','divermotion','v4motion','layoutvisual','bayvisual','repairsense') else None
report['unreal_cpu_percent_mean'] = sum(s['unreal_cpu_percent_of_machine'] for s in samples)/max(1,len(samples))
report['unreal_cpu_percent_peak'] = max((s['unreal_cpu_percent_of_machine'] for s in samples),default=0)
report['tree_cpu_percent_peak'] = max((s['tree_cpu_percent_of_machine'] for s in samples),default=0)
report['job_accounting'] = job_stats
report['cpu_guard_stopped'] = bool(stopped and stopped!='Review timeout')
report['stopped_reason'] = stopped
(record/(label+'-cpu.json')).write_text(json.dumps(samples),encoding='utf-8')
(record/(label+'-result.json')).write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
if package and code==0 and passes and not failures and unchanged:
    receipt={**report,'executable_sha256':hashlib.sha256(package_exe.read_bytes()).hexdigest()}
    (record/'Package'/('shipping-verified.json' if shipping else 'development-verified.json')).write_text(json.dumps(receipt,indent=2),encoding='utf-8')
print(json.dumps(report,ensure_ascii=False),flush=True)
raise SystemExit(0 if code == 0 and (passes or mode=='manual') and not failures and unchanged else 1)
# [AI] 끝
