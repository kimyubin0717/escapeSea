"""기존 팔 구조를 기반으로 손가락이 움직이는 1인칭 메시와 동작을 만든다.

실행: blender -b --factory-startup --python Tools/Presentation/build_diver_fp_actions.py -- [--review]
      (열린 Blender에서는 sys.argv에 '--live'를 넣고 exec: 장면을 비우고 같은 결과를 만든다)
리그(ST-064 재작성):
- ST-063은 Blender 기본 IK가 T자세(팔꿈치 0°)에서 굽힐 방향을 못 찾아 팔이 일자로 펴진 채 목표를 지나쳤고,
  손은 Damped Track이라 손바닥 방향(비틀림)이 제멋대로였다 → 화면에서 '좀비 팔'·뒤집힌 손.
- 이제 어깨·손목·팔꿈치 방향(pole)으로 팔꿈치 위치를 직접 계산하는 2뼈 해석 IK를 쓴다(항상 굽음, 길이 보존).
- 손목 굽힘은 팔뚝 기준 32°로 부드럽게 제한한다. 손바닥 회전은 팔뚝에 분산한다.
- 포즈는 게임 카메라 기준 화면 좌표(NDC x·y, 깊이 m)로 적는다. 목표 구도는 make_fp_reference.py 시트.
게임 카메라(AbyssDiver.cpp FPArms): 눈 = 메시 (0,-0.10,1.62), 몸 기준 25° 내려다봄, 가로 FOV 85°, 16:9.
결과: Source/SourceArt/IntegratedCity/Player/Actions/FirstPerson의 SK_Diver_FP.fbx, FP_*.fbx, Diver_FirstPerson.blend
--review: 게임 카메라로 각 클립 4프레임 렌더(Saved/Automation/Review/FirstPersonActions).
좌표: 블렌더 미터, 앞 -Y, 위 +Z. 손 뼈: +Y 손가락, -Z 손바닥.
"""
import bpy, sys, math
from pathlib import Path
from mathutils import Vector, Matrix, Quaternion

ROOT = Path(__file__).resolve().parents[2] if '__file__' in globals() else Path(r'C:/Users/pkt10/OneDrive/문서/Unreal Projects/mama')
sys.path.insert(0,str(ROOT/'Tools/Presentation'))
import diver_fp_gloves
SRC = ROOT / 'Source/SourceArt/IntegratedCity/Player/SK_Diver.fbx'
LAMP = ROOT / 'Source/SourceArt/IntegratedCity/Equipment/SM_DiveLight.fbx'
OUT = ROOT / 'Source/SourceArt/IntegratedCity/Player/Actions/FirstPerson'
REVIEW = ROOT / 'Saved/Automation/Review/FirstPersonActions'
argv = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
LIVE = '--live' in argv

EYE = Vector((0, -0.10, 1.62)); PITCH = math.radians(25); HFOV = math.radians(85)
CF = Vector((0, -math.cos(PITCH), -math.sin(PITCH)))     # 카메라 앞
CU = Vector((0, -math.sin(PITCH), math.cos(PITCH)))      # 카메라 위
CR = Vector((-1, 0, 0))                                  # 카메라 오른쪽(= 몸 오른쪽)
TX = math.tan(HFOV / 2); TY = TX * 9 / 16
TWIST = 0.85
WRIST_BEND = math.radians(32)
LAMP_GRIP = (0.0, 0.093, -0.043)  # 손바닥 아래 손전등 몸통 중앙
LAMP_BACK = 0.07                  # 손전등 원점(꼬리)에서 쥐는 곳까지


def scr(nx, ny, d):    # 화면 좌표 → 월드 위치
    return EYE + CR * (nx * TX * d) + CU * (ny * TY * d) + CF * d


def cdir(x, y, z):     # 카메라 기준 방향(x 오른쪽, y 위, z 앞) → 월드
    return (CR * x + CU * y + CF * z).normalized()


# 손 키: (프레임, (nx, ny, 깊이), 손가락 방향, 손바닥 방향) — 방향은 카메라 기준.
# 오른손: 손전등 몸통을 위에서 감싸 쥔 손(손등 위, 손가락은 앞·안쪽으로 몸통을 덮음). 손전등은 게임에서 손바닥 아래에 붙는다.
GRIP = ((-0.35, -0.22, 1.0), (-0.42, -1.0, 0.10))
AIM = ((-0.43, -0.12, 1.0), (-0.48, -1.0, 0.10))
AIM_DOWN = ((-0.35, -0.46, 1.0), (-0.38, -1.0, -0.24))
RELAX_L = ((0.20, -0.55, 1.0), (0.60, -0.80, 0.0))   # 왼손: 손끝이 아래·앞(화면 밖으로)
IDLE_R = (0.42, -0.62, 0.40); IDLE_L = (-0.80, -1.10, 0.34)   # 왼손은 거의 화면 밖
CLIPS = {
    'FP_Idle': dict(end=91, loop=True,
        R=[(1, IDLE_R, *GRIP), (46, (0.42, -0.59, 0.40), *GRIP), (91, IDLE_R, *GRIP)],
        L=[(1, IDLE_L, *RELAX_L), (46, (-0.80, -1.07, 0.34), *RELAX_L), (91, IDLE_L, *RELAX_L)]),
    'FP_Swim': dict(end=41, loop=True,
        R=[(1, IDLE_R, *GRIP), (11, (0.44, -0.64, 0.41), *GRIP), (21, (0.40, -0.58, 0.39), *GRIP), (31, (0.43, -0.60, 0.40), *GRIP), (41, IDLE_R, *GRIP)],
        L=[(1, IDLE_L, *RELAX_L),
           (11, (-0.42, -0.52, 0.44), (0.10, 0.10, 1.0), (0.10, -0.20, 1.0)),       # 앞으로 뻗어 손바닥 앞
           (21, (-0.80, -0.62, 0.36), (-0.30, 0.0, 1.0), (-1.0, -0.20, -0.30)),    # 바깥·뒤로 물 젓기(손바닥 바깥)
           (31, (-0.75, -0.95, 0.32), (0.20, -0.20, 1.0), (0.40, -0.80, -0.30)),
           (41, IDLE_L, *RELAX_L)]),
    # 손전등을 가운데로 들어 엄지로 딸깍(손목을 아래로 까딱) 하고 내린다
    'FP_LightToggle': dict(end=25, loop=False,
        R=[(1, IDLE_R, *GRIP), (8, (0.22, -0.40, 0.38), (-0.60, 0.15, 1.0), (-0.55, -1.0, 0.30)),
           (11, (0.22, -0.42, 0.38), (-0.60, -0.10, 1.0), (-0.55, -1.0, 0.0)),
           (14, (0.22, -0.40, 0.38), (-0.60, 0.15, 1.0), (-0.55, -1.0, 0.30)), (25, IDLE_R, *GRIP)],
        L=[(1, IDLE_L, *RELAX_L), (25, IDLE_L, *RELAX_L)]),
    # 상자: 왼손으로 뚜껑을 들어 올리고 오른손은 손전등으로 비춘다.
    'FP_OpenChest': dict(end=46, loop=False,
        R=[(1, IDLE_R, *GRIP), (10, (.38,-.59,.42), *AIM_DOWN),
           (17, (.39,-.64,.42), *AIM_DOWN), (31, (.39,-.57,.40), *AIM),
           (46, IDLE_R, *GRIP)],
        L=[(1, IDLE_L, *RELAX_L), (10, (-0.30, -0.65, 0.44), (0.10, -0.40, 1.0), (0.0, -1.0, 0.2)),
           (15, (-0.30, -0.69, 0.44), (0.10, -0.50, 1.0), (0.0, -1.0, 0.2)),
           (27, (-0.30, -0.35, 0.42), (0.10, 0.40, 1.0), (0.0, -0.4, 1.0)),
           (33, (-0.30, -0.10, 0.40), (0.10, 1.0, 0.3), (0.0, 0.0, 1.0)), (46, IDLE_L, *RELAX_L)]),
    # 금고: 오른손 손전등으로 문을 비추고, 왼손이 다이얼을 집어 좌우로 돌린 뒤 손잡이를 잡고 당긴다
    'FP_OpenSafe': dict(end=61, loop=False,
        R=[(1, IDLE_R, *GRIP), (8, (0.30, -0.45, 0.40), *AIM), (48, (0.31, -0.47, 0.40), *AIM), (61, IDLE_R, *GRIP)],
        L=[(1, IDLE_L, *RELAX_L), (8, (-0.17, -0.38, 0.43), (0.20, 0.17, 1.0), (0.88, -0.48, 0.0)),
           (13, (-0.17, -0.38, 0.43), (0.20, 0.17, 1.0), (0.65, -0.76, 0.0)),
           (19, (-0.17, -0.38, 0.43), (0.20, 0.17, 1.0), (0.94, -0.24, 0.0)),
           (25, (-0.17, -0.38, 0.43), (0.20, 0.17, 1.0), (0.65, -0.76, 0.0)),
           (30, (-0.17, -0.38, 0.43), (0.20, 0.17, 1.0), (0.88, -0.48, 0.0)),
           (38, (-0.25, -0.47, 0.40), (0.50, 0.10, 1.0), (1.0, 0.1, 0.1)),
           (48, (-0.40, -0.60, 0.30), (0.50, 0.10, 1.0), (1.0, 0.1, 0.1)), (61, IDLE_L, *RELAX_L)]),
    # 왼손을 앞 아래로 뻗고, 닿은 뒤 팔꿈치를 접어 물건을 몸 쪽으로 가져온다.
    'FP_Pickup': dict(end=37, loop=False,
        R=[(1, IDLE_R, *GRIP), (12, (0.39, -0.65, 0.42), *AIM_DOWN),
           (20, (0.39, -0.65, 0.42), *AIM_DOWN), (37, IDLE_R, *GRIP)],
        L=[(1, IDLE_L, *RELAX_L),
           (7, (-0.46, -0.64, 0.40), (0.22, -0.30, 1.0), (0.14, -1.0, 0.0)),
           (13, (-0.20, -0.53, 0.48), (0.22, -0.36, 1.0), (0.18, -1.0, -0.10)),
           (16, (-0.20, -0.55, 0.49), (0.25, -0.37, 1.0), (0.46, -0.90, 0.0)),
           (24, (-0.34, -0.51, 0.39), (0.40, -0.05, 1.0), (0.80, -0.22, -0.18)),
           (30, (-0.58, -0.87, 0.33), (0.34, -0.40, 1.0), (0.65, -0.74, -0.10)),
           (37, IDLE_L, *RELAX_L)]),
    # 수리(용접): 왼손이 앞 부품을 붙잡고, 오른손 손전등이 그곳을 비추며 짧게 떨린다(루프)
    'FP_Repair': dict(end=41, loop=True,
        R=[(1 + i * 4, (0.28 + 0.02 * ((i % 3) - 1) * (0 < i < 10),
                        -0.45 + 0.015 * ((i % 2) * 2 - 1) * (0 < i < 10), 0.40), *AIM) for i in range(11)],
        L=[(1, (-0.28, -0.45, 0.42), (0.90, 0.25, 0.6), (0.2, -0.6, 0.8)), (21, (-0.28, -0.43, 0.42), (0.90, 0.25, 0.6), (0.2, -0.6, 0.8)),
           (41, (-0.28, -0.45, 0.42), (0.90, 0.25, 0.6), (0.2, -0.6, 0.8))]),
}
POLE = {'r': Vector((-0.70, 0.10, 0.80)), 'l': Vector((0.70, 0.10, 0.80))}   # 팔꿈치: 아래·바깥·약간 뒤


def ease(t): return t * t * (3 - 2 * t)


def hand_quat(fingers, palm):
    y = cdir(*fingers); z = -cdir(*palm); z = (z - y * z.dot(y)).normalized(); x = y.cross(z)
    return Matrix((x, y, z)).transposed().to_quaternion()


def sample(keys, f):   # 손목 위치(부드럽게)·손 회전(구면 보간)
    def at(k): return scr(*k[1]), hand_quat(k[2], k[3])
    if f <= keys[0][0]: return at(keys[0])
    for a, b in zip(keys, keys[1:]):
        if a[0] <= f <= b[0]:
            t = ease((f - a[0]) / (b[0] - a[0])); (pa, qa), (pb, qb) = at(a), at(b)
            return pa.lerp(pb, t), qa.slerp(qb, t)
    return at(keys[-1])


def frame_mat(y, z, head):
    y = y.normalized(); z = (z - y * z.dot(y)).normalized(); x = y.cross(z)
    m = Matrix((x, y, z)).transposed().to_4x4(); m.translation = head; return m


def solve_arm(rig, side, wrist, hq):
    """2뼈 해석 IK. 팔꿈치는 pole 쪽으로 굽고 길이는 그대로. 팔뚝은 손 비틀림의 TWIST만큼 같이 돈다."""
    up, lo, hd = (rig.pose.bones[n + side] for n in ('upperarm_', 'lowerarm_', 'hand_'))
    a, b = rig.data.bones['upperarm_' + side].length, rig.data.bones['lowerarm_' + side].length
    S = rig.matrix_world @ up.head
    v = wrist - S; d = min(max(v.length, abs(a - b) + 1e-3), (a + b) * 0.995); u = v.normalized()
    x = (a * a - b * b + d * d) / (2 * d); h = math.sqrt(max(a * a - x * x, 0))
    p = POLE[side] - S; p = (p - u * p.dot(u)).normalized()
    E = S + u * x + p * h; W = S + u * d
    zs = 1 if side == 'r' else -1                       # T자세에서 굽힘축 = 뼈 Z (왼쪽은 반대 부호)
    n = (E - S).normalized().cross((W - E).normalized()).normalized() * zs
    up.matrix = frame_mat(E - S, n, S); bpy.context.view_layer.update()
    ly = (W - E).normalized()
    hy = hq @ Vector((0, 1, 0))
    swing = ly.rotation_difference(hy)
    if swing.angle > 1e-5:
        # Ease toward the limit so held poses and neighboring frames do not hit a hard stop.
        bend = WRIST_BEND * math.tanh(swing.angle / WRIST_BEND)
        hq = Quaternion(swing.axis, bend - swing.angle) @ hq
    hz = hq.to_matrix().col[2]
    hz = (hz - ly * hz.dot(ly)).normalized()
    ang = n.angle(hz) if n.length and hz.length else 0.0
    if n.cross(hz).dot(ly) < 0: ang = -ang
    lz = Quaternion(ly, ang * TWIST) @ n
    lo.matrix = frame_mat(ly, lz, E); bpy.context.view_layer.update()
    m = hq.to_matrix().to_4x4(); m.translation = W; hd.matrix = m; bpy.context.view_layer.update()


def setup():
    if LIVE:
        for o in list(bpy.data.objects): bpy.data.objects.remove(o)
        for coll in (bpy.data.actions, bpy.data.armatures, bpy.data.meshes, bpy.data.cameras, bpy.data.lights):
            for x in list(coll): coll.remove(x)
    else:
        bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.fbx(filepath=str(SRC))
    for a in list(bpy.data.actions): bpy.data.actions.remove(a)   # 기존 승인 클립은 FBX 안에 그대로, 여기서는 새로 만들기만
    rig = next(o for o in bpy.data.objects if o.type == 'ARMATURE')
    rig.animation_data_clear()
    for pb in rig.pose.bones:
        for c in list(pb.constraints): pb.constraints.remove(c)
        pb.rotation_mode = 'QUATERNION'; pb.location = (0, 0, 0); pb.rotation_quaternion = (1, 0, 0, 0); pb.scale = (1, 1, 1)
    bpy.context.scene.render.fps = 30
    return rig


ARM = [n + s for s in ('_r', '_l') for n in ('upperarm', 'lowerarm', 'hand')]


def build(rig):
    made = []
    rig.animation_data_create()
    for name, c in CLIPS.items():
        act = bpy.data.actions.new(name); act.use_fake_user = True; rig.animation_data.action = act
        for pb in rig.pose.bones:
            pb.rotation_quaternion = (1, 0, 0, 0); pb.location = (0, 0, 0)
            if pb.name not in ARM:
                for f in (1, c['end']): pb.keyframe_insert('rotation_quaternion', frame=f); pb.keyframe_insert('location', frame=f)
        prev = {}
        for f in range(1, c['end'] + 1):
            bpy.context.scene.frame_current = f
            for _ in range(2):   # 첫 프레임은 이전 장면 평가가 남아 있어 한 번 더 풀어 안정화
                for side, keys in (('r', c['R']), ('l', c['L'])):
                    w, q = sample(keys, f); solve_arm(rig, side, w, q)
            for n in ARM:
                pb = rig.pose.bones[n]; pb.location = (0, 0, 0)
                q = pb.rotation_quaternion.copy()
                if n in prev and prev[n].dot(q) < 0: q.negate()   # 쿼터니언 부호 뒤집힘 방지
                pb.rotation_quaternion = q; prev[n] = q
                pb.keyframe_insert('rotation_quaternion', frame=f); pb.keyframe_insert('location', frame=f)
            diver_fp_gloves.key_fingers(rig,name,f,c['end'])
        made.append((name, act, c['end']))
    return made


def check(rig, made):
    """구운 동작의 손목 위치, 굽힘, 프레임 간 회전과 루프 연결을 확인한다."""
    sc = bpy.context.scene
    for name, act, end in made:
        rig.animation_data.action = act
        err = bend = step = 0.0
        start = {}
        previous = {}
        for f in range(1, end + 1):
            sc.frame_set(f)
            for side, keys in (('r', CLIPS[name]['R']), ('l', CLIPS[name]['L'])):
                hand = rig.pose.bones['hand_' + side]
                forearm = rig.pose.bones['lowerarm_' + side]
                err = max(err, ((rig.matrix_world @ hand.head) - sample(keys, f)[0]).length * 100)
                bend = max(bend, math.degrees(hand.vector.angle(forearm.vector)))
                for bone in (forearm, hand):
                    q = bone.rotation_quaternion.copy()
                    start.setdefault(bone.name, q)
                    if bone.name in previous:
                        step = max(step, math.degrees(2 * math.acos(min(1, abs(q.dot(previous[bone.name]))))))
                    previous[bone.name] = q
        print(f'FP_CHECK {name} wrist_err_cm={err:.2f} bend_deg={bend:.2f} step_deg={step:.2f}')
        assert err <= 1.0 and bend <= math.degrees(WRIST_BEND) + .1 and step < 40, name
        if CLIPS[name]['loop']:
            assert all(abs(q.dot(start[bone])) > .99999 for bone, q in previous.items()), name


def export(rig, made):
    OUT.mkdir(parents=True, exist_ok=True)
    sc = bpy.context.scene
    for name, act, end in made:
        rig.animation_data.action = act; sc.frame_start, sc.frame_end = 1, end
        for o in bpy.context.selected_objects: o.select_set(False)
        rig.select_set(True); bpy.context.view_layer.objects.active = rig
        bpy.ops.export_scene.fbx(filepath=str(OUT / (name + '.fbx')), use_selection=True, object_types={'ARMATURE'},
            axis_forward='-Y', axis_up='Z', global_scale=1, apply_unit_scale=True, add_leaf_bones=False,
            use_armature_deform_only=True, bake_anim=True, bake_anim_use_all_actions=False,
            bake_anim_use_nla_strips=False, bake_anim_simplify_factor=0)
    for obj in bpy.context.scene.objects:
        obj.select_set(obj==rig or (obj.type=='MESH' and obj.find_armature()==rig))
    bpy.ops.export_scene.fbx(filepath=str(OUT / 'SK_Diver_FP.fbx'),use_selection=True,object_types={'ARMATURE','MESH'},
        axis_forward='-Y',axis_up='Z',global_scale=1,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
        add_leaf_bones=False,use_armature_deform_only=True,bake_anim=False)
    rig.animation_data.action=bpy.data.actions['FP_Idle']
    sc.frame_set(1)
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / 'Diver_FirstPerson.blend'), copy=LIVE)


def review_scene(rig):
    """게임 카메라·머리/다리 숨김·손바닥 손전등(게임 FPLamp 배치와 같은 규칙)."""
    sc = bpy.context.scene
    body = next(o for o in bpy.data.objects if o.type == 'MESH' and o.find_armature() == rig)
    hide = {'neck_01', 'head', 'thigh_l', 'thigh_r', 'calf_l', 'calf_r', 'foot_l', 'foot_r', 'ball_l', 'ball_r'}
    gi = {g.index: g.name for g in body.vertex_groups}
    vg = body.vertex_groups.new(name='FP_HIDE')
    vg.add([v.index for v in body.data.vertices if sum(g.weight for g in v.groups if gi.get(g.group) in hide) > 0.5], 1.0, 'REPLACE')
    m = body.modifiers.new('FP_MASK', 'MASK'); m.vertex_group = 'FP_HIDE'; m.invert_vertex_group = True
    cam = bpy.data.objects.new('GameEye', bpy.data.cameras.new('GameEye')); sc.collection.objects.link(cam)
    cam.location = EYE; cam.rotation_euler = (math.pi / 2 - PITCH, 0, math.pi)
    cam.data.sensor_fit = 'HORIZONTAL'; cam.data.angle = HFOV; cam.data.clip_start = 0.10; sc.camera = cam
    light = bpy.data.objects.new('Key', bpy.data.lights.new('Key', 'SUN')); sc.collection.objects.link(light)
    light.rotation_euler = (math.radians(50), 0, math.radians(20))
    sc.render.resolution_x, sc.render.resolution_y = 960, 540
    # 손전등: 게임 FPLamp와 같은 규칙. FP_Idle 첫 프레임에서 시선+6° 방향으로 손바닥 아래(LAMP_GRIP)에 쥐인 자리를
    # 손 뼈 기준으로 기록하고, 이후에는 손에 고정되어 같이 움직인다(상자·금고·줍기에서 손과 따로 놀지 않음).
    before = set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=str(LAMP))
    lamp = next(o for o in bpy.data.objects if o not in before and o.type == 'MESH')
    m = lamp_rest_in_camera(rig, cam)
    hb = rig.matrix_world @ rig.pose.bones['hand_r'].matrix
    rel = hb.inverted() @ (cam.matrix_world @ m)

    def place(scene, *_):
        lamp.matrix_world = (rig.matrix_world @ rig.pose.bones['hand_r'].matrix) @ rel
    bpy.app.handlers.frame_change_post[:] = [h for h in bpy.app.handlers.frame_change_post if getattr(h, '__name__', '') != 'place']
    bpy.app.handlers.frame_change_post.append(place)
    return cam


def lamp_rest_in_camera(rig, cam):
    """FP_Idle 1프레임 손전등 자리(카메라 기준). 게임 C++ 상수(UE 카메라: X 앞·Y 오른쪽·Z 위, cm)도 출력한다."""
    sc = bpy.context.scene; prev = rig.animation_data.action
    rig.animation_data.action = bpy.data.actions['FP_Idle']; sc.frame_set(1)
    fwd = (CF * math.cos(math.radians(6)) + CU * math.sin(math.radians(6))).normalized()
    hb = rig.matrix_world @ rig.pose.bones['hand_r'].matrix
    x = fwd; z = (CU - x * CU.dot(x)).normalized(); y = z.cross(x)
    w = Matrix((x, y, z)).transposed().to_4x4(); w.translation = hb @ Vector(LAMP_GRIP) - x * LAMP_BACK
    m = cam.matrix_world.inverted() @ w
    p = m.translation   # 블렌더 카메라: -Z 앞, +X 오른쪽, +Y 위
    print('FP_LAMP_CAM_UE cm X=%.2f Y=%.2f Z=%.2f' % (-p.z * 100, p.x * 100, p.y * 100))
    rig.animation_data.action = prev
    return m


def review(rig, made):
    REVIEW.mkdir(parents=True, exist_ok=True)
    review_scene(rig); sc = bpy.context.scene
    sc.render.engine = 'BLENDER_WORKBENCH'; sc.display.shading.light = 'STUDIO'; sc.display.shading.color_type = 'MATERIAL'
    for name, act, end in made:
        rig.animation_data.action = act
        for i, f in enumerate(sorted({1, end // 4, end // 2, (3 * end) // 4})):
            sc.frame_set(f); sc.render.filepath = str(REVIEW / f'{name}_{i}_{f:02d}.png')
            bpy.ops.render.render(write_still=True)


rig = setup()
diver_fp_gloves.model(rig)
made = build(rig)
check(rig, made)
export(rig, made)
if '--review' in argv: review(rig, made)
elif LIVE: review_scene(rig)
print('FP_ACTIONS ' + ','.join(n for n, _, _ in made))
