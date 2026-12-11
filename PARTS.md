## ST-067 · 물건 위 막대 제거·손전등 헤드 방향

`World/AbyssWorld.cpp`(HiddenSiteLabel, AddSite·장비 이름표), `World/AbyssRoadSupplies.cpp`(보급 이름표), `World/AbyssInteractionEffects.cpp`(GroundFX 원판·반짝임 숨김), `Public/Game/AbyssGameMode.h`, `Characters/AbyssDiver.cpp`(FPLamp 회전), `Tests/AbyssCensusTest.cpp`(fpfilm 문 열기·헤드 방향·막대 검사), `Tools/run_review.py`(fpfilm 7클립 판정).

## ST-066 · 상호작용 거리, 1인칭 장갑, 수리 카메라

`Game/AbyssGameMode.cpp`, `Game/AbyssCheckpoint.cpp`, `Drone/AbyssDroneComponent.cpp`, `World/AbyssBayDoors.cpp`, `Characters/AbyssDiver.cpp` 및 헤더. 손 원본은 `Tools/Presentation/diver_fp_gloves.py`, `build_diver_fp_actions.py`, `Source/SourceArt/IntegratedCity/Player/Actions/FirstPerson`이며 런타임 에셋은 `Content/IntegratedCity/Player/FirstPerson/Articulated`에 있다.

## ST-065 · 소품 정리 및 1인칭 손목 · 20261211_030443_436932

원본 Harbor_Mk2, `World/AbyssInteriorDressing.cpp`, `Characters/AbyssDiver.cpp`, `Tools/Presentation/build_diver_fp_actions.py`, 기존 `FirstPerson/FP_*` 에셋. 전용 실행 검수는 `Tests/AbyssCensusTest.cpp` 및 `Tools/run_review.py fpfilm`을 사용한다.

## ST-064 · 1인칭 팔 리그 재작성 · 20261210_234959_638816 (활성 EXE/ZIP 동기화 완료)

Tools/Presentation/build_diver_fp_actions.py(2뼈 해석 IK·손 방향 2축·팔뚝 비틀림 60%·화면 좌표 포즈·손목 오차 검사), make_fp_reference.py(목표 구도 시트), import_diver_fp_actions.py(fpimport), Source/SourceArt/IntegratedCity/Player/Actions/FirstPerson/*, Content/IntegratedCity/Player/FirstPerson/FP_*, Characters/AbyssDiver.cpp·h(FPLamp 손 고정 bFPLampGripped, 조명 채널 1), Tests/AbyssCensusTest.cpp(fp_* 10컷·gripped 검사). 백업 C:/Users/pkt10/EscapeSeaFPArms20261210/Before.

## ST-063 · 1인칭 전용·팔 동작 · 20261210_st063

Characters/AbyssDiver, Game/AbyssGameMode, World/AbyssWorld, AbyssCityTypes.h, Player/AbyssController, UI/AbyssHUD, Content/UI/scripts(experience·menu), Tests(Smoke·Exploration·Experience·Balance·Finale·Census), Tools/Presentation(build/import_diver_fp_actions), Tools/run_review.py.

## ST-062 · 어그로 해제·잠수함 부속품 · 20261210_st062

AI/AbyssHunters.cpp, Game/AbyssEscape.cpp, Public/Game/AbyssGameMode.h, World/AbyssWorld.cpp, Tests/AbyssBalanceTest.cpp·AbyssConsistencyCheck.cpp·AbyssRepairSenseReview.cpp·AbyssCensusTest.cpp.

## ST-061 · 어두운 바다·손전등 확장 · 20261210_st061

World/AbyssWorld.cpp, Game/AbyssGameMode.cpp·Public/Game/AbyssGameMode.h, Characters/AbyssDiver.cpp, World/AbyssInteractionEffects.cpp, Tests/AbyssDiverComfortReview.cpp·AbyssCensusTest.cpp·AbyssPresentationTest.cpp, Tools/QA/inspect_map_sites.py.

## ST-060 · 컷어웨이 무채색·플레이어 점·ESC/TAB · 20261210_st060

World/AbyssWorld.cpp, UI/AbyssHUD.cpp, UI/AbyssUIComponent.cpp·Public/UI/AbyssUIComponent.h, Content/UI/scripts/app.js·admin.js, Tests/AbyssCensusTest.cpp, Tools/IntegratedCity/apply_cutaway_grey.py, Tools/run_review.py, Tools/QA/inspect_map_sites.py, Content/IntegratedCity/Props/M_CutawayNeutral.

## ST-059 · 탐험 지도·배경 건물 배치 · 20261210_st059

Public/World/AbyssExplorationComponent.h, Private/World/AbyssExplorationComponent.cpp, UI/AbyssHUD.cpp, Player/AbyssController.cpp, Characters/AbyssDiver.cpp, UI/AbyssUIActions.cpp·AbyssUIState.cpp, Save/AbyssSaveService.cpp, Drone/AbyssDroneRules.cpp, Game/AbyssServiceHub.cpp, World/AbyssWorld.cpp, Game/AbyssGameMode.cpp·.h, Content/UI/scripts/app.js·drone.js·admin.js, Tests/AbyssCensusTest.cpp·AbyssExperienceTest.cpp, Tools/QA/inspect_map_sites.py.

## ST-058 · 바닥 발광만 · 20261210_st058

World/AbyssInteractionEffects.cpp, World/AbyssInteriorDressing.cpp, Public/Game/AbyssGameMode.h.

## ST-057 · 드론 탐색 빛기둥·바닥 밝힘·은신처·손전등 기절 · 20261209_st057

World/AbyssInteractionEffects.cpp, World/AbyssRoadSupplies.cpp, AI/AbyssHunters.cpp, UI/AbyssHUD.cpp, Save/AbyssSaveService.cpp, Public/Game/AbyssGameMode.h, Public/World/AbyssSite.h, Tools/IntegratedCity/apply_props.py(M_FloorGlow), Tests/AbyssCensusTest.cpp, Config/DefaultGame.ini.

## ST-056 · 드랍 빛기둥·해초·책상·정비소 단차 · 20261209_st056

World/AbyssInteractionEffects.cpp(드랍 빛기둥), World/AbyssWorld.cpp(해초 무더기·장비 책상·10% 어둡게), Characters/AbyssDiver.cpp(은신 중심 이동), Game/AbyssGameMode.cpp(예비 산소통·UpdateBuilding 탈출 예외), Game/AbyssEscape.cpp(셔터 말림), Public/Game/AbyssGameMode.h(1.1배·상수), Public/World/AbyssSite.h(BeaconFX). 에셋 Source/SourceArt/IntegratedCity/Props20261209, Tools/IntegratedCity/apply_props.py, Tools/QA/apply_bay_fix.py·inspect_map_sites.py·probe_departure_path.py. 검수 Tests/AbyssCensusTest.cpp(propsvisual), Tests/AbyssRepairSenseReview.cpp.

## ST-052~055 · 속도·시점·버프·정비소·실내·텍스처 · 20261209_st052_055

정비소: Tools/QA/apply_bay_expand.py. 버프: Content/UI/scripts/buffs.js·app.js·styles/theme.css. 실내: Source/SourceArt/IntegratedCity/Interior20261209(int_kit.py·make_textures.py), Tools/IntegratedCity/apply_interior_kit.py, World/AbyssInteriorDressing.cpp, AbyssGameMode.h(BeaconMaterials·BeaconLights). 텍스처: Source/SourceArt/IntegratedCity/Texture20261209/make_detail.py, Tools/IntegratedCity/apply_weathering.py, /Game/IntegratedCity/Weathering. 검수: Tests/AbyssCensusTest.cpp(bay_*, inside_*), AbyssFinaleReview.cpp(입구 번쩍임 촬영), Tools/QA/film_check.py.

## ST-050~051 · 한국어 패치·출항 경로·콘티 · 20261209_013251_962542

번역: Content/UI/scripts/ko.js(KO_TEXT·KO_NAMES·동적 정규식), UI/AbyssHUD.cpp, World/AbyssWorld.cpp KoreanLabel·SetLabelText, 글꼴 /Game/IntegratedCity/Presentation/F_WorldLabelKR(labelfont 모드), 로고 Content/UI/images/logo.png. 출항 경로: Game/AbyssEscape.cpp phase 1, 측정 Tools/QA/probe_departure_path.py(departprobe). 콘티: Tools/QA/make_storyboard.py, Saved/Automation/Review/Storyboard20261209. 활성 EXE/ZIP 동기화 완료.
## ST-047b~049 · 출항 연출·수리 외형·톤 · 20261208_234225_921610

출항/촉수/짓눌림 사망: Game/AbyssEscape.cpp(시간 상수는 AbyssGameMode.h Escape*Time), 사망 화면 Content/UI/scripts/app.js·ending.js·styles/theme.css(.crush), 안내 UI/AbyssUIState.cpp failureTip, 확인 영상 Tools/QA/film_check.py. 수리 외형: Game/AbyssGameMode.cpp UpdateSubmarineStageLook, Tools/IntegratedCity/blender_sub_stage_models.py·apply_sub_stage_models.py(substageapply), 원본 Source/SourceArt/IntegratedCity/NautilusMk2. 톤: Tools/IntegratedCity/apply_tone.py(toneapply), Tools/QA/grade_tone_cuda.py, Source/SourceArt/Tone20261208(manifest/Original/Graded), 조사 inspect_tone.py(toneinspect). 백업 C:/Users/pkt10/EscapeSeaRepairLook20261208/Before, C:/Users/pkt10/EscapeSeaTone20261208/Before. 활성 EXE/ZIP 동기화 완료.
## ST-046~047 · 후반·오프닝 영상 · 20261208_222015_155266

후반: Game/AbyssEscape.cpp·Public/Game/AbyssGameMode.h의 원본 KR_Grab 반복·공격1회·수영 복귀·카메라/엔딩 암전, Content/UI/videos/ending-win.webm의 자유 상승2초 편집. 시작: GitHub2595e95의 Content/UI/scripts/opening.js·index.html·styles/theme.css·videos/opening.webm(46초 원본). 재생 인스턴스 이벤트 격리 보완. 기존1인칭·에셋·배치 유지.

검수: Tests/AbyssFinaleReview.cpp(25), Tools/run_review.py --film·manual --background, Tools/test_opening_ui.cjs 및 ending/runtime/experience/drone, 탈출26/저장34. 도구 README 최신 절과 PROGRESS 근거 참조. 모든 활성 EXE/ZIP 동기화 완료.

## ST-045 · 1인칭 전환 · 20261208_211047_388172

기능: Characters/AbyssDiver.cpp·Public/Characters/AbyssDiver.h, Player/AbyssController.cpp, Content/UI/scripts/experience.js·menu.js. GitHub d0e851b 반영 및1인칭 손전등 절대회전 보완. 검수: Tests/AbyssFirstPersonReview.cpp·GameMode 전용 진입점, Tools/run_review.py repairsense --first-person(각33); 저장34/Shipping finale20. Tools/README.md 참조. 원본/Shipping/활성 EXE·ZIP 동기화, ST-044 로컬 에셋/소스 유지. 최초 실패와 후속 PASS 근거는 PROGRESS 최신 ST-045.

## ST-043 · 새 실물 UI · 20261205_212214_018998

GitHub ui-deep-sea-horror a096bd3의 Content/UI/scripts/drone.js·menu.js·styles/theme.css와 images/button.png·clock.png·lamps-off.png·lamps-on.png·remote.png·slate-s.png만 적용. 현재 F 출항/포획 안내와 ST-042 QTE는 보존. 회귀: Tools/test_drone_ui.cjs(33), test_runtime.cjs, 원본/Shipping/활성 repairsense --finale --shots-only(각20), Development 저장34/최종입력8. 배포 메타 Tools/QA/publish_local_release.py. 검수·첫 입력 실패의 비교 결과·백업은 PROGRESS 최신 ST-043. 원본·활성 EXE/ZIP 동기화 완료.

## ST-042 QTE 변화·탐색 UI 최적화

QTE: Game/AbyssGameMode.cpp(연속 위치/속도 차이), UI/AbyssUIState.cpp(속도 전달), UI/AbyssUIComponent.cpp(QTE30Hz), Content/UI/scripts/app.js·styles/theme.css(녹색 구간/속도 표시·미리보기 판정). 최적화: Game/AbyssExperienceComponent.cpp의 Journal/NearbyLandmarks. 회귀: Tests/AbyssThreatReview.cpp·AbyssOptimizationReview.cpp, Tools/test_runtime.cjs. 실행/결과는 Tools/README.md·PROGRESS 최신 절. 사용자 후속 설정 목록 EDITOR_SETUP_TODO.txt는 아직 구조 변경하지 않았으며 완료 통보 후 해당 파트만 연결한다.

## ST-041 종료 상태·중단 복구 검증

수정: Game/AbyssGameMode.cpp(종료 정리·첫 결과 고정·같은 Tick 드론 gate), AI/AbyssHunters.cpp(종료 후 공격 전환 거부), Game/AbyssEscape.cpp(종료 후 시작/출항/조타/스킵/Tick 거부). 검수: Tests/AbyssConsistencyCheck.cpp 및 GameMode.h의 전용 entry, Tests/AbyssPerformance.cpp의 검수용FHD/리소스/디버그 계측. 실행: Tools/run_review.py consistency, QA/consistency_lifecycle_review.cjs. 배포 메타: QA/publish_local_release.py ST-041 설명. 전체 보고서 SYSTEM_CONSISTENCY_REVIEW_20261203.txt 및 PROGRESS 최신 절. SourceArt·맵·모델 변경 없음.

## ST-040 최종 포획·탑승 직후 입력

Game/AbyssEscape.cpp: 크라켄 접근/자세, 리그 kr_tentL_1·kr_tentR_1에 연결한 촉수, 상승 후 감싸기, 원본 문·해치의 정규 크기/방향과 런타임 소켓 닫힘/복원. UI/AbyssUIComponent.cpp 및 헤더: 첫 F 입력 전처리와 해제. Player/AbyssController.cpp: 네이티브 F 경로. 회귀는 Tests/AbyssEscapeTest.cpp(26), AbyssFinaleReview.cpp(--finale --shots-only,20). 재질은 RepairBay/Materials/M_KrakenGripSkin_001, 설정 도구 enable_escape_arm_material.py. 제작 메시 재생성·맵 재배치 없음. 근거 FinalePolish20261202.

## ST-039 잠수함 운전석·출항

E 탑승/F 출항 상태는 Game/AbyssEscape.cpp 및 GameMode/Controller/UIActions, UI scripts/drone.js·app.js·admin.js에 있다. 원본 내부 조립 정렬은 Tools/IntegratedCity/align_cockpit.py로 한 번 수행했다. 선체·내부는 동일 원점, 내부의 기존 문/레버2개만 함께 이동했으며953액터를 보존했다. 기존 사용자 배치 정렬 도구를 재실행하지 않는다. 검증: escape21, repairsense --finale --shots-only17. 근거 Cockpit20261202.

## ST-038 완료 · 20261202_173209_793169

현재 사용자 배치의 마커 연결은 Tools/IntegratedCity/align_user_layout_markers.py, 저장맵 보존 검수는 verify_user_layout_markers.py. Editorverify --layout-sync로7개 연결과949개 사용자 transform을 확인한다. 현재 배치를 다시 읽지 않고 정렬 스크립트를 재실행하지 않는다. 근거: PROGRESS.md 및 UserLayout20261202/completion.json.

---

## ST-032~037 완료 · 20261202_164605_730539

ST-032~037 완료, 활성 배포 20261202_164605_730539. 동작은 Game/AbyssServiceHub.cpp·GameMode/Checkpoint, AI/AbyssHunters.cpp, World/AbyssWorld.cpp·AbyssExploration.cpp(안전 스폰), Drone/AbyssDroneComponent.cpp, Characters/AbyssDiver.cpp, Player/AbyssController.cpp, UI/AbyssUI*.cpp 및 Content/UI/scripts/admin.js. 검수는 Tests/AbyssServiceHubReview.cpp, Tools/QA/service_hub_review.cjs. 새 모델은 Content/IntegratedCity/ServiceHubFinal, 제작 원본은 Source/SourceArt/IntegratedCity/ServiceHub20261202/ServiceHub.blend. 상세는 PROGRESS.md.

---

최신 활성 배포 **20261202_000654_000719**: ST-029~031 완료. 잠수부는 `Characters/AbyssDiver.cpp`, 도로 보급은 `World/AbyssRoadSupplies.cpp`·`AbyssRoadSupplySpans.h`, 저장은 `Save/AbyssSaveService.cpp`다. 국소 검수 `Tests/AbyssDiverComfortReview.cpp`, 실행 `Tools/run_review.py repairsense <label> --diver-comfort`(Shipping은 `--package --shipping` 추가). 아래는 이전 완료 요약이다.

최신 활성 배포 **20261201_200148_231709**: ST-028 완료. 런타임 변경은 `Private/Game/AbyssGameMode.cpp`, `Private/World/AbyssInteractionEffects.cpp`, `Public/Game/AbyssGameMode.h`이며 새 국소 검수는 `Private/Tests/AbyssOptimizationReview.cpp`다. 실행은 `Tools/run_review.py repairsense <label> --optimization` 및 기존 `--threat`. 상세 측정은 REVIEW_REPORT.md다. 아래는 이전 완료 요약이다.

# mama 작업 파트 · 현재 경로만 사용

최신 활성 배포 **20261201_192515_910509**에 ST-027 오늘 GitHub 장비형 UI·결과 영상 3개를 적용했다. UI 원본은 `Content/UI`, 결과 영상 연결은 `scripts/ending.js`, 새 검사는 `Tools/test_ending_ui.cjs`다. 이전 게임 동작과 맵을 보존했다. 아래는 이전 완료 요약이다.

최신 활성 배포 **20261130_223704_694771**에 ST-022~026을 반영했다. 변경 위치는 `Game/AbyssEscape.cpp`, `Game/AbyssGameMode.cpp`, `AI/AbyssHunters.cpp`, `UI/AbyssUIState.cpp`, `Content/UI`, 원본 Harbor_Mk2 맵이다. 관련 실제 검수는 `Tests/AbyssFinaleReview.cpp`, `AbyssThreatReview.cpp` 및 기존 탈출/수리/저장 검사로 한정한다. `Tools/README.md`의 최신 실행법을 따른다. 아래는 이전 완료 요약이다.


현재는 후속 저장 선택/빈 기록 재시작/잠수함 내부 이동까지 EXE·ZIP에 반영한 **20261129_204034_059515**다. 아래 추가 당시의 배포 대기 설명은 이력이다.

원본은 C:/Users/pkt10/OneDrive/문서/Unreal Projects/mama다. 사용자 기획은 GAME_DESIGN.md, 현재 진행은 PROGRESS.md, 검증은 TEST_RESULTS.md·REVIEW_REPORT.md, 미완료는 FINAL_REVIEW_TODO.md를 따른다.


최신 활성 배포 **20261129_204034_059515**에 ST-001~019가 반영됐다. 카메라 가림, 정비소/부속 이동, 어두운 조명 선택·손전등·자원 회복, 고립 테트라포드 제거까지 에디터/Development·Shipping/활성 EXE·ZIP 동기화와 실제 배포 실행 검수 완료. 기능 전체는 FEATURES.md다. 소스는 이 프로젝트에서 수정하고 LIVE_PROJECT_RULES.md의 반영 절차를 따른다.

## 수정 위치

| 파트 | 현재 경로 |
|---|---|
| 진행·자원·상호작용·수리·탈출 | `Source/mama/Private/Game` |
| 잠수부·동작·이동·카메라 | `Source/mama/Private/Characters` |
| 입력·직접 검수용 지속 입력 보조 | `Source/mama/Private/Player/AbyssController.cpp` |
| 몬스터·가로등 관심·간격 회피 | `Source/mama/Private/AI/AbyssHunters.cpp` |
| 월드·실내·기습 스폰·상호작용 표시 | `Source/mama/Private/World` |
| 인벤토리 | `Source/mama/Private/Inventory` |
| 메뉴·HUD·브라우저 연결 | `Content/UI`, `Source/mama/Private/UI` |
| 저장·복원 | `Source/mama/Private/Save/AbyssSaveService.cpp` |
| 드론·상태이상 | `Source/mama/Private/Drone`, `Status` |
| C++ 검수·성능 계측 | `Source/mama/Private/Tests` |
| 공용 선언 | `Source/mama/Public`의 대응 파트 |
| 현재 맵 | `Content/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2.umap` |
| 실제 게임 에셋·재질 | `Content/IntegratedCity` 및 해당 참조 에셋 |
| 제작 원본 | `Source/SourceArt` — 해당 모델 작업에서만 접근 |
| 빌드·단일 검사 | `Tools/BuildMama.py`, `Tools/run_review.py`, `Tools/review_cpu.py` |
| 패키지 검수 | `Tools/QA/package_game_review.py` — 생성 작업 폴더 `C:/Users/pkt10/MamaCityBlender/PackageBuild`, 원본 코드 분석 대상으로 사용하지 않음 |
| 국소 레벨 수정 | `Tools/IntegratedCity`의 해당 수정 스크립트만 |

## 남은 범위와 검색

수동 전체 완주·실제 청취·전체 화면 비율/모달·장시간 메모리/재시작 검수는 미완료다. 완료한 패키징·전체 월드 생성·모든 에셋 임포트를 반복하지 않는다.

요청 파트와 직접 의존 파일만 읽는다. SourceArt는 해당 모델 작업에서만 접근한다. 생성 빌드/PackageBuild/배포 폴더를 원본 코드로 편집하지 않는다. Saved/Automation/Review는 정확한 증거 파일만 읽는다.

옛 중지·날짜별 이력·구형 맵 안내/코드·촬영 컷과 완료 검수 부산물은 _Archive/20261129_cleanup에 보존했다. 보관소와 배포 백업은 기본 검색·AI 읽기·실행 대상이 아니다. 사용자가 특정 자료의 확인/복원을 명시한 경우만 접근한다. 사용자 SaveGames·설정·GUID·승인 모델은 보존한다.
