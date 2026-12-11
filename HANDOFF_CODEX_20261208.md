> **완료(2026-12-08 23:42, 20261208_234225_921610):** 아래 ST-047b·048·049와 배포는 Claude가 모두 수행했다. 결과는 PROGRESS.md 최신 절 참조. 이 문서는 기록용이다.

# Codex 인수인계 · 2026-12-08 (ST-047b 완료 / ST-048·049 미완료)

Claude Code가 작업하던 사용자 요청 3건 중 1건을 마치고, 나머지 2건을 Codex가 이어서 실행하도록 정리했다. 먼저 `AGENTS.md`, `LIVE_PROJECT_RULES.md`를 따른다. 원본만 수정하고, 끝나면 에디터와 활성 EXE/ZIP까지 반영한다.

## 사용자 요청 원문(요약)

1. 오프닝 영상처럼 수리 후 장면을 만들어 달라. 크라켄이 촉수를 뻗을 때와 잠수함이 정비소를 빠져나갈 때가 부자연스럽다. → **ST-047b 완료(코드·에디터 검수까지)**
2. 잠수함 수리 단계가 밖에서 티가 나게 모델링/재질을 수정해 달라. → **ST-048 미완료**
3. 모든 오브젝트의 텍스처를 오프닝 분위기(녹회색 탁한 안개·스포트라이트)에 맞게 통일해 달라. Blender나 CUDA를 사용해도 된다. → **ST-049 미완료**

사용자가 선택한 방식: 2번은 "모델+재질 둘 다", 3번은 "텍스처 파일까지 재가공"(원본 백업 필수).

## ST-047b 완료 내용 · 출항/촉수 연출

- 변경 파일은 `Source/mama/Private/Game/AbyssEscape.cpp` 하나다. Phase1 타이밍만 바꿨고, 전체 6.5초 길이, 2.8초 컷, 스킵, 테스트 계약은 유지했다.
  - 잠수함: 0~1.2초에 140cm 들어 올려 계류를 풀고, 0.5~2.6초에 기울며 선회한다. 이전에는 1.2초 만에 제자리 180° 회전했다. 이어서 Y 1.2~4.5초, Z 1.5~3.3초 대각선 상승을 하고, 상승 중에는 기수를 7° 든다. 촉수가 명중하는 `GrabHit`(4.3초)에 감쇠 진동(Jolt)으로 선체가 끌려가듯 흔들린다.
  - 크라켄: 아래쪽 어둠(-250cm)에서 떠오르며 접근한다(2.6~4.7초). 크라켄 키라이트는 2.8~4.1초에 서서히 밝아져 오프닝처럼 조명으로 드러난다. 공격 클립은 3.5초에 시작한다.
  - 촉수: 팔마다 0.4초 동안 들어 올리고 뒤로 젖히는 예비동작, 0.4초 동안 ease-in(3제곱)으로 한 번에 휘두르는 강타, 명중 후 0.6초 동안 감싸기 순서로 움직인다. 두 번째 팔은 0.22초 늦게 시작한다. 비행 중에는 스플라인 접선이 위로 휘는 채찍 곡선이고, 감싸기 동안 기존 승인 곡선으로 블렌드된다.
  - 카메라 흔들림 기준 시각을 4.7초에서 `GrabHit`으로 옮겼다.
- 검수: `python Tools/run_review.py repairsense depart1208b --finale --shots-only --film`에서 25/25 PASS, 사용자 저장 보존, CPU 2논리/16.66%. 프레임 비교 이미지는 `Saved/Automation/Review/Depart20261208/`의 `after-departure.jpg`(수정 후), `before-cuts.jpg`(수정 전), `opening-reference.jpg`(참고 영상)다.
- **아직 하지 않은 일: Development/Shipping 패키징과 활성 EXE/ZIP 배포.** ST-048·049까지 끝낸 뒤 한 번에 배포한다. 중간에 끊기면 이 항목만이라도 먼저 배포한다.

## ST-048 · 잠수함 수리 단계 외형(다음 작업)

현재 구조는 `Game/AbyssGameMode.cpp`의 `UpdateSubmarineModel()`에 있다.

- `Repaired[0]`(전력): 내부 `SM_Sub2_Interior_Repaired`만 교체된다. **밖에서 안 보인다.**
- `Repaired[1]`(선체): `SM_Sub2` → `SM_Sub2_Repaired`. 손상 선체와의 차이는 균열 44면·녹 39면뿐이다. 수리 선체에는 돔 유리·배터리·부품·프로펠러가 한꺼번에 들어 있다.
- `Repaired[2]`(추진): 뒤쪽 점광원 하나뿐이다.

조사 결과(`Tools/QA/blender_sub_islands.py`): 프로펠러 날개는 수리 선체의 x -4.36~-4.19 Chrome 섬 5개(각 96면)다. 손상 선체에는 4개만 있고 1개(y -0.08~0.08, z 1.67~2.17)가 없다. 소켓은 `SOCKET_Repair_Hull`(-1.7,1.03,2.36), `Repair_Pipe`(-1.05,0.6,2.87), `Repair_Prop`(-4.28,0,1.67), `Headlight_1~4`, `DomeShard_1~6`이다(m 단위, UE에서는 ×100).

목표 단계표:

| 단계 | 바깥에서 보이는 변화 |
|---|---|
| 0 고장 | 선체 측면(Repair_Hull)에 찢어진 구멍과 바깥으로 휜 장갑판 5~6장, Repair_Pipe에 늘어진 케이블 3가닥, 프로펠러 날개 부러짐(1~2장만 남김), 선체 도색이 녹·이끼 낀 어두운 톤 |
| 1 전력 | 전조등 4개(Headlight 소켓) 스포트라이트와 렌즈 발광, 창문·상태등 발광, 도색은 여전히 더러움 |
| 2 선체 | 수리 선체로 교체(구멍·장갑판·케이블 사라짐, 돔 유리), 깨끗한 도색 |
| 3 추진 | 별도 메시 `SM_Sub2_Propeller` 부착·회전, 추진부 발광, 기포 |

실행 순서:

1. 백업: `Source/SourceArt/IntegratedCity/NautilusMk2/Reviewed/*.blend`와 `Content/IntegratedCity/NautilusMk2/Meshes/SM_Sub2*.uasset`을 날짜 폴더에 복사한다.
2. Blender 헤드리스: `python C:/Users/pkt10/.claude/skills/blender-core/scripts/run_in_blender.py --blend <in.blend> <script.py> -- --save <out.blend>`. 실시간 Blender MCP는 이번 세션에서 연결되지 않았다.
   - `SM_Sub2_Reviewed.blend`에 손상 지오메트리를 추가한다. 기존 재질(M_Sub_Rust, M_Sub2_DarkMetal, M_Sub_Crack)을 재사용하고 **메시/오브젝트 이름 `SM_Sub2`는 유지한다**(FBX 재출력 시 이름이 바뀌지 않게 할 것).
   - `SM_Sub2_Repaired_Reviewed.blend`에서 프로펠러 날개 5섬과 허브를 `SM_Sub2_Propeller`(원점=허브 중심)로 분리하고, 수리 선체에서는 제거한다.
   - 기존 FBX 옆에 FBX를 출력하고(`SM_Sub2.fbx`, `SM_Sub2_Repaired.fbx`, 신규 `SM_Sub2_Propeller.fbx`), `blender-asset-qa`의 qa_check를 실행한다.
3. UE 재임포트: `Tools/IntegratedCity/import_assets.py`의 Mk2 임포트 설정을 재사용해 같은 에셋 경로에 재임포트한다(소켓·재질 슬롯 보존 확인). 신규 프로펠러를 임포트한다. 맵 배치는 다시 정렬하지 않는다(ST-038/039 주의).
4. 코드 `UpdateSubmarineModel()`:
   - `!Repaired[1]`이면 PaintWhite/PaintOrange/Antifoul 슬롯에 MID를 적용한다. 기본 Material의 `Param` 벡터를 어둡고 녹색 쪽으로 바꾼다(예: ×(0.45,0.5,0.42)).
   - `Repaired[0]`이면 Headlight 소켓 4개에 SpotLight와 LampLens 발광 MID를 붙인다.
   - `Repaired[2]`이면 Repair_Prop 소켓에 프로펠러 컴포넌트를 붙이고 Tick에서 회전시킨다. `AbyssEscape.cpp`의 `EscapeVessels` 이동에도 함께 따라오는지 확인한다.
   - 기존 `RepairSystemLamp*`, `RepairPowerLight`, `RepairDriveLight`의 이름과 동작은 테스트가 의존하므로 유지한다.
5. 검수: `repairsense <label>`(기존 수리 외형 항목 `cabin_matches_power_stage`, `hull_matches_hull_stage`, `repair_lights_match_stage`), `--finale --shots-only --film`. LIVE 규칙 9에 따라 실제 E 입력으로 단계별 화면을 확인하고, 단계 0~3 외부 캡처 4장을 비교한다.

## ST-049 · 전체 톤 통일(그 다음 작업)

조사 완료: `python Tools/run_review.py toneinspect <label>` → `Saved/Automation/Review/Tone20261208/inspection.json`(재질 537, 텍스처 204). 분석은 `python Tools/QA/tone_stats.py <inspection.json>`으로 한다.

- 재질 489개는 기본 Material이고 그중 단색 `Param`/`Color` 벡터가 349개다. 35개는 FBXLegacyPhong MIC(`DiffuseColor`)다. 고채도 121개.
- 텍스처는 `Textures/AbyssalCity` 103, `IntegratedCity/Seafloor` 30, `Monsters` 20, `Player` 12, `Materials/AbyssalCity` 9, `Shipwreck` 6, `Geometry` 2개다. `UI/images` 22개는 **제외**(UI).

원칙(사쿠라이 #graphics: 최종 출력·톤 통일, 판정 있는 물체 강조):

- 환경/배경: 오프닝 톤. 채도 -30~40%, 색상을 녹회색으로(선형공간에서 대략 ×(0.90,1.0,0.92)), 하이라이트 압축.
- **상호작용·아이템 강조색(줍는 부품 M_Part_*, 장비 M_BCD/M_Fin/M_Reg/M_Welder/M_DiveLight, Hazard, 수리 표시등)은 채도 -10% 정도만** 줄여 가독성을 유지한다.
- 분홍·보라 네온(CP_Orchid_Tube, CP_Ultraviolet, ContainerBlue 등)은 호박색/청록 쪽으로 색상을 이동하고 채도를 크게 낮춘다.
- 노멀/러프니스/마스크(비 sRGB) 텍스처는 건드리지 않는다. BaseColor/Diffuse(sRGB)만 처리하고, Emissive는 채도만 약하게 줄인다.

실행 순서:

1. 백업: 대상 `.uasset`과 원본 이미지를 날짜 폴더에 복사한다.
2. UE에서 대상 텍스처 소스를 PNG/TGA로 내보낸다(AssetExportTask).
3. CUDA 일괄 보정: `C:/Users/pkt10/venvs/cuda/Scripts/python.exe`(torch cu132, bf16)로 sRGB→선형→보정→sRGB를 적용한다. 결과는 `Source/SourceArt/Tone20261208/`에 둔다. 원본 이미지는 덮어쓰지 않는다.
4. UE에서 같은 텍스처 에셋으로 재임포트해 참조를 유지한다. 단색 재질은 vector parameter 기본값을 같은 변환으로 수정한다(기본 Material의 expression 접근 방법을 먼저 1개로 검증). 해당 패키지만 저장한다.
5. 맵 `LV_..._Harbor_Mk2`의 ExponentialHeightFog 색과 PostProcess(채도 0.85, 그림자 청록-녹, 게인 약간 녹색)를 오프닝 참고 이미지에 맞춘다.
6. `run_review.py`에 `toneapply` 모드를 추가해(스크립트 `Tools/IntegratedCity/apply_tone.py`) 재실행 가능하게 하고, 전후 캡처를 비교한다(`bayvisual`, `--finale --film`).

## 마무리(공통)

`Tools/QA/package_game_review.py --prepare` → 패키징 → 관련 패키지 실행 검사 → `python Tools/run_review.py releasepublish <label>` 순으로 진행한다. 활성 경로 4곳 동기화와 사용자 저장 보존을 확인한다. 이어서 PROGRESS.md·FINAL_REVIEW_TODO.md·PARTS.md·TEST_RESULTS.md를 실제 결과로 갱신한다.
