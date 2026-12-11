## ST-067 · 물건 위 파란 막대 제거·손전등 헤드 방향 · 20261211_132116_379698

쿼터뷰용 68° 눕힌 이름표와 바닥 원판·반짝임을 그리지 않게 해 1인칭에서 물건 위에 뜨던 파란 막대를 없앴다. 1인칭 손전등은 메시 헤드(+X)가 앞을 향하도록 FPLamp 회전을 FRotator(6,0,0)으로 고쳤다. fpfilm에 문 열기 단계·헤드 방향·막대 판정을 넣어 에디터·Shipping·활성 EXE 각각 7클립 통과(헤드 정면 최소 0.954, 막대 0). 활성 EXE/ZIP 동기화·저장 보존 확인.

## ST-066 · 상호작용 거리, 1인칭 손가락, 수리 카메라 · 20261211_034714_376188

일반 상호작용을 160cm로 늘리고 회수·수리 유지 거리를 195cm에 맞췄다. 전용 1인칭 장갑은 양손 관절 30개와 장비를 잡는 뼈를 추가한 별도 스켈레톤을 사용한다. 수리 중에는 정비소 내부에서 선체와 잠수부 경계를 화면에 맞추고, 수리가 끝나면 눈 카메라로 돌아온다. 에디터와 Shipping에서 거리·파지·수리 카메라를 검증했다. 활성 EXE·ZIP을 동기화하고 사용자 저장 보존을 확인했다.

## ST-065 · 비기능 소품 정리 및 1인칭 손목 · 20261211_030443_436932

Harbor_Mk2 원본에서 장식용 잠수 장비 3개, 실내 작업대·랙·상자 63개, 창고 선반 4개, 충돌 없는 차량 모형 16개를 제거했다. 월드 재로드로 86개 제거를 확인했다. 실내 장식 사물함·선반·작업대 생성도 제거했다. 에디터와 Shipping에서 실제 장비 2종 획득과 1인칭 시퀀스 6구간을 확인했다. 활성 EXE·ZIP을 동기화하고 실행 파일·Paks 해시 일치 및 사용자 저장 보존을 확인했다.

## ST-064 · 1인칭 팔 리그 재작성 · 20261210_st064

Blender 5.2 라이브로 게임 카메라(눈 0,-0.10,1.62·25° 내려다봄·가로 FOV85)를 재현해 확인하며 build_diver_fp_actions.py를 재작성(해석 IK·손 2축·팔뚝 비틀림). 레퍼런스 make_fp_reference.py. AbyssDiver.cpp: 손전등 손 고정·조명 채널 1. fpimport PASS, propsvisual fp_* 10컷(gripped=1, 손목 위치 Blender와 일치), FFmpeg FilmCheck/fpfilm064.mp4(13.2초).

## ST-063b · 손 표시·손전등·정비소 문 · 20261210_st063b

Characters/AbyssDiver.cpp(손 표시 조건·손전등 카메라 부착), World/AbyssBayDoors.cpp(신규), World/AbyssWorld.cpp(SetupBayDoors·안개), Game/AbyssGameMode.cpp·h(상호작용 -4/-5·TickBayDoors), Tests(Census BAY_GAP 닫힘/열림·FP_REST, ServiceHub 문 4검사, Finale 문 열고 걷기, DiverComfort 손전등 값), Tools/QA/probe_bay_openings.py·run_review bayprobe.
## ST-063 · 1인칭 전용·팔 동작 · 20261210_st063

Characters/AbyssDiver.cpp·h(1인칭 고정, FPArms·FPLamp·FPFill, PlayFirstPerson/UpdateFirstPerson, 시선 고정 이동), Game/AbyssGameMode.cpp(컷어웨이 제거, 손전등·상자·금고 동작 연결), World/AbyssWorld.cpp·AbyssCityTypes.h(벽 기록 제거), Player/AbyssController.cpp(F5 제거), UI(AbyssHUD·experience.js·menu.js 문구), Tools/Presentation/build_diver_fp_actions.py(Blender)·import_diver_fp_actions.py(run_review fpimport), Source/SourceArt/IntegratedCity/Player/Actions/FirstPerson/*, Content/IntegratedCity/Player/FirstPerson/FP_*.
## ST-062 · 어그로 해제·잠수함 부속품 · 20261210_st062

AI/AbyssHunters.cpp(bDark·bConcealed, 기억 즉시 해제, 공격 조건), Game/AbyssEscape.cpp(SealSubmarineFittings 분리), Public/Game/AbyssGameMode.h, World/AbyssWorld.cpp(시작 시 호출), Tests: AbyssBalanceTest·AbyssConsistencyCheck·AbyssRepairSenseReview(새 규칙), AbyssCensusTest(sub_area·sub_close·sub_walk 촬영, SUB_FLOAT/SUB_BETWEEN 진단 로그).
## ST-061 · 어두운 바다·손전등 확장 · 20261210_st061

World/AbyssWorld.cpp(BuildImportedCity 끝: 안개·하늘광·후처리), Game/AbyssGameMode.cpp·.h(AmbientDarken, 태양광 시간 경과 밝기에 곱함), Characters/AbyssDiver.cpp(손전등 수치), World/AbyssInteractionEffects.cpp(책상 위 장비 GroundFX 위치), Tests: AbyssDiverComfortReview(75m 손전등 검사), AbyssCensusTest(edge_dark·flash_cone 컷), AbyssPresentationTest(장비 시야 진단 로그), Tools/QA/inspect_map_sites.py(조명·안개·후처리·맵 바깥 조사).
## ST-060 · 컷어웨이 무채색·플레이어 점·ESC/TAB · 20261210_st060

AbyssWorld.cpp(CityWallGlass를 M_CutawayNeutral로), Tools/IntegratedCity/apply_cutaway_grey.py + run_review.py 'cutawaygrey' 모드, AbyssHUD.cpp(PlayerGreen, 범례, 선택 이름 위치), AbyssUIComponent(.h/.cpp: ForwardUIKey, FDepartureInput에서 ESC·TAB 선처리, 포커스 재시도, SyncClock), app.js(지도 중 화면 비움), admin.js(지도 중 정비소 배너 숨김), AbyssCensusTest.cpp(UI_KEY_CHECK 3종).
## ST-059 · 탐험 지도·배경 건물 배치 · 20261210_st059

새 컴포넌트 World/AbyssExplorationComponent(.h/.cpp): 안개 비트 격자 + 투명 텍스처(UpdateTextureRegions), 건물 목록(CityInteriors + 배경 부지), ApplyBuildingLayout(Seed)(원래 부지 안에 맞는 블록만, FootprintHitsRoad 분리축 검사, 구역 4×4 할당), ToJson/Restore(seed·grid·explored base64·found·waypoint). GameMode Exploration 생성·BuildImportedCity 끝에서 초기화·Tick Advance. 저장 'exploration' 필드(복귀 지점 검사 전에 복원, 옛 저장 호환). 입력: AbyssController [M]/↑↓/Enter, drone.js·AbyssUIActions(map_*), app.js 지도 중 HTML HUD 숨김. 드론 기능 ID 5 '레이더 확장'(Scores·Draw 가변 길이, 직렬화 0~5). HUD: DrawNavigationMap 안개·방향 통일, DrawWorldMap, DrawWaypoint. 검수 propsvisual에 EXPLORE_CHECK(layout/fog)·lots_overhead·map_world·waypoint_hud.
## ST-058 · 바닥 발광만 · 20261210_st058

AbyssInteractionEffects.cpp(빛기둥·점광원 끔, 거리 18/35m), AbyssInteriorDressing.cpp(입구 FloorGlowISM·EntryFloorGlows, 빛기둥 인스턴스·점광원 제거).

## ST-057 · 드론 탐색 빛기둥·바닥 밝힘·은신처·손전등 기절 · 20261209_st057

AbyssInteractionEffects.cpp: BeaconFX = 루트 + FloorGlow(/Engine/BasicShapes/Plane + /Game/IntegratedCity/Props/M_FloorGlow, apply_props.py에서 생성) + BeaconBeam + BeaconLight, DropScanActive()가 드론 선택(0/1)에 따라 빛기둥·점광원을 켬. AbyssRoadSupplies.cpp: ExtraHideCount(8) 해초 은신처를 도로 후보에서 골라 Sites 맨 뒤에 추가(저장 검증은 뒤쪽 Kind 4 허용). AbyssHunters.cpp: FlashlightOnEnemy·FlashStuns(Lit/Blind), AbyssHUD.cpp: 괴물 머리 위 게이지. 검수 propsvisual에 drop_near/far/scan, kelp_wide, stun_blind(STUN_CHECK) 추가. DefaultGame.ini에 /Engine/BasicShapes 쿡.
## ST-056 · 소품·밝기·속도·정비소 단차 · 20261209_st056

블렌더 Source/SourceArt/IntegratedCity/Props20261209/props.py(SM_KelpClump·SM_GearTable) → Tools/IntegratedCity/apply_props.py(run_review propsimport, /Game/IntegratedCity/Props, M_Kelp WPO). 맵 수정 Tools/QA/apply_bay_fix.py(run_review bayfix, 셔터 Z 0.535배·바닥판 X 0.987배, 영수증·umap 백업 BayLayout20261209). 탈출 셔터는 AbyssEscape.cpp에서 윗변 고정 축소(2%까지). UpdateBuilding은 EscapePhase>0이면 실내 판정을 끄고 TickEscapeEncounter가 매 프레임 호출. 드랍 빛기둥은 AbyssInteractionEffects.cpp(BeaconFX·BeaconLight·DropBeaconColor). 예비 산소통 재충전 AbyssGameMode::Tick(StartingReserveTanks·TankRefillClock). 검수 모드 propsvisual(해초 은신·드랍 원경·장비 책상), mapinspect(맵 조사).
## ST-052~055 · 속도·시점·버프·정비소·실내·텍스처 · 20261209_st052_055

ST-052: 몬스터 속도 0.85배. 정비소는 apply_bay_expand.py(run_review bayexpand)로 셸을 X축 S≈1.162 확장, 동쪽 끝 고정·서쪽 -5300, 문·게이트는 런타임 원점 기준이라 함께 이동.
ST-053: F5 시점 전환·1인칭 기포, ESC 실제 일시정지, buffs.js buff-face 래퍼·theme.css 버프 트레이 재배치, index.html?scenario= 미리보기.
ST-054: int_kit.py(Blender 5.2) → apply_interior_kit.py(run_review interiorkit)로 텍스처·M_Int_PBR/Glow/Beam·메시 9종 임포트(ISM 사용 플래그 필수). AbyssInteriorDressing.cpp가 방 21개·소품 222·입구 23·바닥 3589·벽등 262 배치. UpdateInteriorBeacons가 Tick에서 펄스.
ST-055: make_detail.py로 비늘·마모 디테일 텍스처 생성, apply_weathering.py(run_review weathering)로 84개 적용(영수증 weathering-applied.json, 재실행 시 이중 적용 없음). 어류 비늘은 UV 9회 반복, 테두리 발광 (.014,.045,.05).
## ST-050~051 · 한국어 패치·출항 경로 수정·콘티 · 20261209_013251_962542

ST-050: ko.js에 남은 알림/안내/장소 이름 29개와 동적 문구 정규식 7개를 추가했다(노드 검사 22개 문구 영어 잔존 0). C++ 대체 HUD·미니맵 문구를 한국어로 바꿨다. 3D 월드 라벨은 표시 단계에서만 번역(KoreanLabel)하고, 미번역 시 LABEL_UNTRANSLATED 경고를 남긴다(실행 로그 0건). TextRender용 오프라인 글꼴 F_WorldLabelKR은 Noto Sans KR(OFL)로 ASCII 95자+한글 66자를 구웠다(run_review labelfont, Tools/IntegratedCity/make_label_font.py). 시작 로고 logo.png를 같은 돌 질감의 "이스케이프 씨"로 교체했다(원본 백업 C:/Users/pkt10/EscapeSeaKorean20261209/Before). 메뉴·로딩·탑승 자막의 Escape Sea/NAUTILUS도 한국어로 바꿨다.

ST-051a: departprobe(Tools/QA/probe_departure_path.py)로 측정한 결과, 기존 경로는 1.8~2.3초 정비소 지붕과 겹쳤다. 선체 메시 기준점이 치우쳐 있어 최종 위치 -2600에서도 꼬리가 지붕 가장자리에 걸렸다. 새 경로: 0.5~2.6초 제자리 선회, 1.4~3.8초 Y -3000 직진(문 통과, 높이 +80), 3.4~5.0초 +1920 상승. 문 상승 290→420, 2.8초 외부 카메라는 정비소 옆(+X)으로, 크라켄 몸은 해저 위(+500)로 제한했다. 측정 651지점 충돌 0.

ST-051b: 사용자 확정(수정 포함)대로 AbyssEscape.cpp를 바꿨다. 제자리 선회 삭제(Heading 고정 180°), 문·게이트 0.9초 개방, 0.2~2.5초 Y -2800 직진 후 2.5~8.0초 Y -1400·Z +1920 느린 대각선 상승. 외부 컷 2.5초, 카메라는 진행 항로 앞쪽(런타임 생성 건물 가림 해소). 크라켄은 (-3000,900,-300)→(-700,700,100) 뒤편 정비소 밖에서 접근, 5.6초 촉수, 8.6초 1인칭 조타. 실패(phase 5)는 3.4초 짓눌림: 선체 폭 -34%·높이 -42% 압착, 진동, 피 입자 96개, 이후 EndRun(false, 짓눌림 사유). 결과 화면은 .crush(nautilus-wreck 배경)·전용 실패 안내, 결말 영상(아귀 hit) 생략. 성공 상승 4.5→6.5초. 테스트 escape 28·finale 25 갱신. 사용자 상시 지시로 연출은 FFmpeg 확인 영상으로 검수(LIVE_PROJECT_RULES 10, Tools/QA/film_check.py). census는 기존과 같이 탈출 전 촬영 단계에서 Review timeout(이번 변경과 무관, 보류 유지).

검수: 에디터 consistency 61·editorverify·repairsense 28·visual 30·finale film 25, UI JS 테스트 8종, Development 61, Shipping finale 25·수리 18, 배포 후 활성 EXE finale 25 PASS. 저장 보존. 배포 3경로 실제 바이너리 해시 56D467AD30B4(이전 540A77824F99) 및 에셋 utoc 동일. 정정: 직전 ST-047b~049 보고의 "EXE 해시 동일"은 164KB 런처를 비교한 것이었다(배포 도구의 88파일 검증은 별도로 통과).
## ST-047b~049 · 출항 연출·수리 단계 외형·전체 톤 통일 · 20261208_234225_921610

ST-047b: 오프닝 영상 참고. 잠수함 계류 해제 상승→기울어진 선회→대각 상승, 명중 시 감쇠 흔들림. 크라켄이 아래 어둠에서 떠오르며 키라이트가 서서히 밝아지고, 촉수는 0.4초 예비동작→0.4초 강타→0.6초 감싸기(Game/AbyssEscape.cpp).

ST-048(모델+재질): Blender로 손상 선체 SM_Sub2에 실제로 뚫린 파공 2곳(어두운 깔때기·찢긴 판 7장·녹물 자국)과 늘어진 케이블 3개를 만들고 프로펠러 날개 2개를 제거했다. 수리 선체에서 프로펠러를 SM_Sub2_Propeller로 분리하고 SOCKET_PropAxis를 추가했다(Tools/IntegratedCity/blender_sub_stage_models.py, 재임포트 substageapply). 런타임 UpdateSubmarineStageLook: 선체 수리 전 도색 오염(재질 4슬롯 감광), 1단계 전력 복구 시 전조등 4개와 렌즈 발광, 3단계 추진 복구 시 프로펠러 장착·회전. 로그 SUB_STAGE_LOOK으로 단계별 적용을 확인했다(000/100 오염4, 110 수리 메시, 111 프로펠러).

ST-049: 색 텍스처 69개를 원본 PNG로 내보낸 뒤 CUDA(RTX 5060)로 재보정했다(Tools/QA/grade_tone_cuda.py). 환경은 채도 0.62·녹회색, 분홍/보라 네온은 청록, 아이템·장비·잠수함·생물은 채도 0.88만 적용했다. 동일 에셋에 재임포트하고 압축/sRGB/그룹 설정 변경 0건을 확인했다. 단색 재질 파라미터 346개와 상수 색 노드 156개도 같은 변환으로 바꿨다(원래 값은 manifest 기준이라 재실행해도 누적되지 않음). Harbor_Mk2 맵의 안개·후처리도 녹회색으로 조정했다(Tools/IntegratedCity/apply_tone.py, run_review toneapply). 노멀·마스크·UI는 바꾸지 않았다. 원본 PNG는 Source/SourceArt/Tone20261208/Original에 두었고, 원래 uasset 백업은 C:/Users/pkt10/EscapeSeaTone20261208/Before에 있다.

검수: 에디터 repairsense 28·finale film 25·consistency 61·editorverify, Development 61, Shipping finale 25·수리 18, 배포 후 활성 EXE finale 25 모두 PASS. 저장 보존. 88파일 배포 검증. 첫 releasepublish는 Development 패키지 검증 기록이 없어 실패했고, consistency --package --logic-only 실행 후 재배포해 성공했다.
## ST-046~047 · 후반 영상 연결·새 오프닝 통합 · 20261208_222015_155266

ST-046: FFmpeg 스킬로 원본7초 성공 영상(1280×720,24fps,VP9)과 실제 게임 전후 프레임을 비교했다. 게임에서 이미 탈출한 뒤 영상 첫 장면에서 다시 붙잡히는 흐름을 확인해, 원본5~7초의 자유 상승 구간만2초로 편집했다. 앞0.25초/뒤0.4초 검은 페이드, 전체48프레임 디코딩·첫/끝 휘도0 확인. 사망 영상2개는 유지했다. 원본 영상은 Before에 보존했다.

크라켄은 숨겨진 대기부터 공격을 반복하던 대신 접근 수영→포획 공격1회→원본 KR_Grab 반복→탈출 수영으로0.25초 블렌딩한다. 기존 감싸기/분리 모프·게임 판정·모델/맵/리그는 변경하지 않았다. 조타/외부 카메라 컷은 짧은 암전으로 가리고, 종료 직전 검은 프레임에서 편집 엔딩으로 연결한다. 재시작 때 페이드는 해제한다. 코드: Game/AbyssEscape.cpp·GameMode.h, 검수 Tests/AbyssFinaleReview.cpp와 Tools/run_review.py --film.

ST-047: 작업 중 새 업로드2595e95(2026-12-08 21:54 KST)를 재조회해 확인했다. first-person-view의 시작 영상·opening.js·index·CSS4파일만 병합하고 기존 후반/1인칭/로컬 에셋 수정을 보존했다. 원본 opening.webm46초 VP9,1280×720,5,822,732바이트 SHA-256 d1b6b86ed309b809593bd6dd869c0fdd937dbeab00b0a2ea40a02daf3674696a 일치. 영상 자체는 편집하지 않았다. 이전 영상의 늦은 오류가 새 영상을 닫는 문제를 JS 검사로 재현하고 현재 인스턴스 확인으로 보완했다.

실제 CEF 새 잠수 버튼→SPACE 건너뛰기→정상 게임, 다시 시작 메뉴→46초 끝까지 재생→정상 새 게임을 확인했다. 각new1회·영상 중 게임 시간 정지·실제1280×720 재생 PASS. 반복 클릭/종료/오류/초기 정체/이전 콜백/이어하기·저장 불러오기/동작 감소 설정 JS PASS. 시작 영상 진단은 백그라운드·저장 격리·CEF 진단 포트를 사용했고, Shipping 후반 검수는 진단 포트 없이 실행했다.

최종 원본/Shipping/활성 교체 EXE 후반25항목씩, 탈출 로직26, Development 저장34, 읽기 전용 editorverify PASS. JS opening/ending/runtime/experience/drone PASS. 에디터 빌드·Development/Shipping 패키징 성공·source_unchanged 확인. PackageBuild·Build/Windows·ZipTest·ZIP 동기화, 88파일 해시·ZIP CRC·사용자 저장/설정 보존. CPU2논리/16.66% 제한·보호 중지 없음.

전후 비교는 실제 게임을 약8Hz로 샘플링해 FFmpeg로 묶었다. 전체 프레임이나 FPS 성능 측정으로 해석하지 않는다. 전체 수동 완주·청취·장시간 메모리/성능·모든 실패 조합은 이번 범위가 아니다. 기존 미완료는 유지한다.

근거: C:/Users/pkt10/EscapeSeaFinale20261208/completion.json·before.mp4·after.mp4·before-cuts.jpg·after-cuts.jpg·video-check.json·Opening/native-result.json·native-opening*.png. 원본/배포 실행 결과 Saved/Automation/Review/finale1208-*-result.json 및 opening1208-native-result.json, Package/published.json. Shipping/활성 실제 JSON은 C:/Users/pkt10/MamaCityBlender/PackageReview/finale1208-ship·finale1208-active의 FinaleReview/runtime.json.

## ST-045 · GitHub 1인칭 시점 변경 · 20261208_211047_388172

escapeSea/first-person-view afe3025(기능 d0e851b,2026-12-07)의 변경을 비교했다. 이미 적용된 UI6ff3b52는 유지하고 잠수부 cpp/h·컨트롤러·조작안내 JS2개 총5파일을 원본에 반영했다. C는1/3인칭 전환, V는1인칭에서3인칭 복귀, 눈높이/FOV85·상하80도·몸/손전등 모델 숨김을 사용한다. 줍기/설치/은신/수리/회수/사망은 잠시3인칭, 종료0.35초 뒤1인칭 복귀하며 피격은1인칭 유지. 기존 ST-043 UI와 ST-044 에셋/동작·로컬 소스 변경을 보존했다.

첫 실제 렌더 검사에서 손전등 방향 불일치를 발견했다. 애니메이션 손을 부모로 둔 손전등에1인칭 동안 절대 회전을 사용하고3인칭 복귀 시 기존 상대 회전을 복구하도록 최소 보완했다. 같은 검사가 보완 후 PASS. 첫 실행은 초기 렌더 정체 후180초 제한으로 중단되었고 실패/시간초과 기록은 보존했다. 후속 통과를 전체 FPS·장시간 성능 안정성으로 해석하지 않는다.

최종 원본/Shipping/실제 활성 EXE 각각1인칭33항목 PASS. 실제 컨트롤러 C/V 키·잠수부 Tick·렌더, 상하 시선·손전등 방향·카메라/몸 숨김·동작별 자동 전환과 복귀·메뉴/인벤토리 전환 차단을 확인했다. 동작 상태는 검수에서 격리 준비했으며 전체 수동 플레이는 아니다. Development 저장34, Shipping 실제 출항/조타/재시도/탈출20, 읽기 전용 editorverify PASS. 관련 experience/runtime/drone JS(QTE1,024시도 포함) PASS.

에디터 증분 빌드·Development/Shipping 패키징 성공, source_unchanged 확인. PackageBuild·Build/Windows·ZipTest·ZIP을 20261208_211047_388172로 동기화하고 86파일해시·ZIP CRC·사용자 저장/설정을 보존했다. 기존 로컬 수정 55파일의 크기/수정시각 보존 확인. 엔진/패키징은 CPU2논리/16.66% 제한·백그라운드 실행, CPU 보호 중지 없음. 과거 harbor/census 시간초과, 장시간 메모리·전체 수동 완주·청취·다른 PC 검수는 별도로 유지한다.

근거: C:/Users/pkt10/EscapeSeaUpdate20261208/completion.json·Before·editor-build*.log, Saved/Automation/Review/fp1208-*-result.json·FirstPersonReview/runtime.json·Package/published.json. Shipping/활성 검수는 C:/Users/pkt10/MamaCityBlender/PackageReview/fp1208-ship·fp1208-active의 FirstPersonReview/runtime.json 및3개 화면 PNG.

## ST-044 · GitHub 에셋 d35ab7c 반영(새 술래 2종·크라켄 v6·잠수부/등각류/기간투라 동작) · 20261207_195903_265423

UnderwaterHideSeek_Assets d35ab7c(2026-11-30)와 현재 프로젝트를 비교해 바뀐 것만 반영했다. 기존 클립은 경로·이름을 유지하고 뼈 트랙만 원본으로 교체(레벨·코드 참조 유지). 새 테이크는 기존 이름 규칙으로 추가.
- 잠수부: v5 동작 24클립(Swim 49·SwimFast 21·SwimIdle 144 등) 미터 원본으로 교체(reimport_git_rigs.py -abyssdiveronly). DV_Idle_Stand/Vertical/SwimIdle_Long 3개는 게임 미사용이라 만들지 않음.
- 등각류·기간투라: 동작 v5 교체. 크라켄 v6: 메시 가중치 재임포트(재질·물리 유지), 기존5 교체+새6(Alert·Death·Grab·SwimFast·TurnL/R).
- 새 생물: 악마불가사리(11동작)·바다거미(10동작) 재질·텍스처 포함 임포트. 보물상자 매복 술래를 지점 번호로 등각류/불가사리/바다거미 3종 순환(AbyssExploration.cpp), +Y 정면 보정(AbyssHunters.cpp ForwardY). 다이버B 메시는 잠수부 스켈레톤 공유로 임포트만(게임 미연결).
- 도구: Tools/Presentation/apply_github_update_20261207.py, Tools/QA/check_new_crawlers.py, export_anim_poses.py에 새 생물 추가.

검증: CUDA 원본 대조(gpu_git_vs_unreal.py) 몬스터 전 클립 프레임 수 일치·최대 0.18cm. 잠수부는 미터 스켈레톤(크기비 0.01) 기준 v5 동작 일치(Swim 계열 최대 0.59cm). Hide/Death/Pickup 등은 잠수부 원본 동작 그대로 유지(사용자 승인 동작, 교체 대상 아님). 새 술래 3종 Idle/Search/Attack 접두사 연결·재질 PASS.
회귀: exploration 29·presentation 265·movement 157·escape 26·balance 48·rigreview PASS, 저장 보존. Development/Shipping 패키징(source_unchanged), Shipping pickupreview 2·패키지 balance 48(2회)·editorverify PASS. releasepublish로 Build/Windows·ZipTest·ZIP·PackageBuild 갱신, 86파일 검증·저장 보존.

12-01~12-04 변경 뒤 갱신되지 않던 검사 조건 정리(게임 로직 변경 없음): 시작점=사용자 12-02 배치 표식(X=-2360), 평소 대기는 수영 대기(선 자세는 바닥 줍기만), 문틀 통과 스윕 180→100cm(Market_2 실내 매대), 길가 보급 제외 집계, 속도 ×1.2 기대값, 1단계 단말 순서 위반만 확인. balance 손전등 검사는 8000cm 높이에서 늦게 보이는 건물 윗층(AbyssUpperStorey)이 간헐적으로 가려 20000cm로 옮기고 경계값을 GAME_DESIGN 48m에 맞춰 50m로 조정.

남은 문제: harbor는 290항목 PASS 후 마지막 단계에서 Review timeout. 3번째 수리 뒤 즉시 승리를 기대하지만 12-02부터 탈출 연출(EscapePhase)로 바뀌어 기다리다 멈춤(탈출 자체는 escape 26 PASS). census도 Review timeout. 재시도 2회 후 보류.
## ST-043 · GitHub 실물 UI 적용 · 20261205_212214_018998

ui-deep-sea-horror a096bd3(2026-12-02)의 새 UI만 원본 Content/UI에 병합했다. 이미지6개는 LFS SHA-256·크기·PNG 형식을 확인했다. 목표/저장 기록판·시계·수리/탈출 표시등·A/D 조타 단추·드론 조종기와 종료 문구를 반영했다. 최신 main의 탑승 대기/F 출항·크라켄 포획 안내·녹색 QTE/속도/30Hz 갱신을 보존했다. C++·맵·모델·사용자 배치는 변경하지 않았다.

드론/조타 JS33항목, runtime QTE1,024시도, 체크포인트 메뉴·일시정지·엔딩 UI PASS. 브라우저720p/FHD의6화면씩12화면·이미지 디코딩·화면 경계·A/D 키/클릭 PASS(주입된 UI 상태이며 실제 게임 검수와 구분). 원본 에디터 및 Shipping·활성 교체 EXE의 탑승/출항/조타/재시도/탈출20항목씩 PASS. Development 저장34 및 최종 입력8·CEF 연결/첫 화면 표시 완료 PASS. 읽기 전용 에디터 연결 PASS.

첫 Development 입력 실행 ui1205-dev는 UI 첫 화면 표시 완료 전에 마우스 회전 검사에서 실패하고 종료 시 비정상 코드가 발생했다. UI3파일만 이전 상태로 되돌린 비교 실행8항목과 새 UI 복원 후 실행8항목은 모두 PASS. 로딩 시점 영향 가능성이 있으나 원인은 미확정이며 결함 수정 완료로 처리하지 않는다. 로그/실패 결과를 보존했다.

Development/Shipping 증분 패키징 성공, PackageBuild·활성 Build/Windows·ZipTest·ZIP 동기화. 86파일해시·ZIP CRC·저장/설정 보존 PASS, 변경UI9파일은 원본/3실행 경로/ZIP 추가 대조. CPU2논리/16.66% 제한 유지·보호 중지 없음. 전체 수동 완주·청취·장시간 안정성은 이번 검수 범위가 아니다.

근거: C:/Users/pkt10/EscapeSeaUI20261205/completion.json·visual-result.json·Before, Saved/Automation/Review/ui1205-*-result.json 및 Package/published.json. 실제 Shipping/활성 실행 근거는 C:/Users/pkt10/MamaCityBlender/PackageReview/ui1205-ship 및 ui1205-active의 FinaleReview/runtime.json.

## ST-042 완료 · QTE 변화·탐색 UI 최적화 · 20261204_221426_757759

QTE를 먼저 개선했다. 성공 구간20~72%(기본 폭17%), 직전 대비 위치 최소18%p·속도 최소0.3배 차이를 보장하며 속도0.75~1.55배는 한 시도 안에서 일정하다. UI의 어두운 금색 덮어쓰기를 밝은 녹색으로 수정하고 속도 라벨·실제 판정 위치 최대30Hz 전송을 추가했다. HTML 미리보기도 같은 랜덤 구간으로 판정한다. 화면에 표시되는 위치를 브라우저가 별도 예측하지 않는다.

Journal의 방문 방별 전체 사이트 재검색을 단일 집계로 변경하고, NearbyLandmarks는 거리로 먼저 제외한 뒤 이름을 계산한다. 영구 캐시는 추가하지 않았다. 실제23방/88사이트·각200회 비교에서 에디터 방문 기록14.182→3.077ms, Shipping24.946→4.735ms. Shipping 근처 건물1.445→1.196ms. 함수 시간이며 전체 FPS 향상/메모리 증가 해결을 뜻하지 않는다.

관련 JS(1,024시도·30Hz DOM 재사용 포함), 원본 최적화19·QTE/위협18·실제 CEF 회수3회/레이아웃, Development 저장34, Shipping 최적화19·QTE/위협18 및 활성 교체 EXE 회수3회 통과. 에디터·Development/Shipping·PackageBuild·활성 Build/Windows·ZipTest·ZIP 동기화,80파일해시·ZIP CRC·사용자 저장/설정 보존 확인. CPU2논리/16.66% 제한 유지, CPU 보호 중지 없음.

사용자 후속 요청의 에디터 설정/코드 정리 목록은 EDITOR_SETUP_TODO.txt. 저장 표지/조명·부품 BP·수리 표시등부터 준비하며 사용자가 완료를 알린 뒤 해당 생성 코드만 제거한다. 미노출 속성이 필요한 항목은 선행 작업을 명시했다. 목록의 구조 변경은 아직 하지 않았다. 기존 장시간 메모리·FHD/GPU·전체 수동 완주 등 미확인 항목은 유지한다.

근거: Saved/Automation/Review/OptimizationReview/runtime.json, optimize1204-editor/qte1204-editor/qte1204-visual 결과, PackageReview/optimize1204-ship 및 qte1204-ship, optimize1204-dev-save-result.json, qte1204-active-result.json, Package/published.json. 원본8파일 백업: C:/Users/pkt10/MamaOptimize20261204/Before.

## 사용자 보류·다음 재개 위치 · 2026-12-03

남은 검증은 사용자가 내일 확인하기로 했다. 추가 실행은 멈추고 `FINAL_REVIEW_TODO.md` 맨 위에 메모리→FHD 지연→누적 계측→미정 기준→실제 플레이 검수 순서를 기록했다. 활성 배포 `20261203_012035_398512`와 기존 통과 결과를 보존한다. 자동 일정은 설정하지 않았다. 다음 재개 요청 시 해당 메모와 Consistency20261203 근거부터 이어 간다.

## ST-041 · 상태 일관성·중단 복구 검증 · 20261203_012035_398512

종료 상태 정리/중복 종료/늦은 탈출 입력 결함을 재현해 최소 수정했다. 원본·Development·Shipping·활성 교체 EXE61검사, 저장34·탈출26·위협17·비교11·Shipping 정비소/F8 41·탈출20 및 활성 EXE 탈출20 통과. 실제FHD1920×1080 디버그 화면, 정상 UI 새 게임3회/맵 재시작2회,12회 저장 복원을 수행했다. 원본/에디터/PackageBuild/활성 EXE/ZipTest/ZIP 동기화,80파일해시·CRC·사용자 저장/설정 보존 확인. CPU2논리/16.66% 제한 유지, CPU 보호 중지 없음.

전체 검증 완료는 아니다. 최종 반복의 현재 월드1188액터/1666컴포넌트/UI1은 유지되나 RSS3382.3→3627.7MiB 증가 원인 미확정. FHD Tick33.3ms초과111회/50ms초과55회/최대5059.4ms(로딩·재시작 포함), 안정60~144FPS·GPU/입력 지연·장시간 누수 없음은 미인증. 비치명 피격 취소/시각 판정 오차/최대 지연/메모리 예산 기준 미정. 전체 수동 완주·청취·다른 PC·모든 이벤트 조합은 미검증으로 유지한다.

전체 보고서 `SYSTEM_CONSISTENCY_REVIEW_20261203.txt`, 근거 `Saved/Automation/Review/Consistency20261203/completion.json`·판정표·상태표·전후 runtime JSON·프레임 원본. 복구 Before 및 소스/빌드 해시 보존.

## ST-040 완료 · 최종 포획 연출·첫 F 입력 · 20261202_225644_453605

크라켄 본체가 접근하며 기울고, 원본 공격 애니메이션을 항상 갱신하도록 했다. 기존 감싸기 촉수는 원본 리그의 kr_tentL_1/kr_tentR_1에서 이어지며, 잠수함 상승 후 감싸도록 순서를 조정했다. 카메라를 넓히고 연결 피부를 어두운 유기체 재질로 맞췄다. 원본 메시·모션 교체, 맵 재배치는 하지 않았다.

출항 시 문/해치/레버/로커를 올바른 장착 소켓 위치에 닫고 정상 크기와 방향을 유지한다. FBX 소켓의100배 마커 스케일·좌표계 회전 및 같은 소켓 재연결 시 스냅 생략 문제를 분리했다. 원래 정박 transform과 소켓 이름은 메모리에 저장하여 리셋 때 복원한다. 사용자 저장/설정과 배치는 보존했다.

F는 브라우저 초점/화면 상태 갱신 전 Slate 키 입력에서 즉시 받으며 네이티브 경로도 보완했다. 입력 전처리기는 종료 시 해제한다. 실제 Slate F 이벤트, 탑승 즉시 F(화면 상태 전달 전), 포획/해제/재시도, 부품 정렬·원복 검증을 포함했다.

에디터 모듈·저장맵 검증, 탈출 로직26·실제 렌더20, Development 저장34, Shipping20·활성 교체 EXE20을 통과했다. 원본/Development/Shipping/활성 EXE/ZipTest/ZIP을 동기화하고 파일 해시·ZIP CRC·사용자 저장 보존을 확인했다. 전체 수동 완주·장시간 안정성은 별도 검수로 유지한다. 근거: Saved/Automation/Review/FinalePolish20261202/completion.json 및 Package/published.json.

## ST-039 완료 · 잠수함 탑승·출항 · 20261202_220846_876752

원본 Blender 선체·내부 모델은 정상이었다. Unreal에서 내부 부품이 선체 옆으로300cm 어긋나 있어 기존 내부/문/레버3액터를 선체 원점·회전·크기에 맞췄다. 나머지953액터의 사용자 배치·태그를 보존했으며 메시 교체나 다운로드는 하지 않았다.

최종 수리 후 별도 탈출구로 이동하는 대신 선체 가까이에서 E로 탑승한다. 1인칭 운전석에서 정지 대기하다 F로 출항한다. A/D 조타와 크라켄 포획·비상 조타·재시도·탈출 연출을 유지한다. 출항 경로는 연출용 고정 경로이며 자유 항해 기능은 추가하지 않았다.

에디터 빌드·저장맵, 탈출 로직21, UI26 및 runtime/ending UI, 실제 렌더 탈출17, Development 저장34, Shipping 탈출17 및 활성 교체 EXE 탈출17검사를 통과했다. Development/Shipping·활성 EXE·ZipTest·ZIP 동기화 및 해시·CRC·사용자 저장/설정 보존을 확인했다. 전체 수동 완주·장시간 안정성 검수는 별도 항목으로 남긴다. 근거: Saved/Automation/Review/Cockpit20261202/completion.json 및 Package/published.json.

## ST-038 사용자 배치·마커 연결 완료 · 20261202_173209_793169

최신 활성 배포 **20261202_173209_793169**. 사용자가 에디터에서 변경한956액터의 현재 배치를 맵 재로드 없이 읽고, 저장/드론 마커2개와 분리된 가로등 조명5개만 정렬·부모 연결했다. 나머지949액터의 위치·회전·크기가 그대로인 것을 적용 전후와 저장맵 재로드로 확인했다. 액터 이름/태그와 사용자 저장·설정을 보존했다. C++·메시 에셋은 변경하지 않았다.

- 저장 단말기의 새 위치/방향에 맞춰 SaveAnchor를 `(-4320,19200,18)`로 이동하고 단말기 자식으로 연결했다.
- 드론 정비대의 새 위치/높이에 맞춰 Recovery 마커를 `(-2100,19200,140)`으로 이동하고 정비대 자식으로 연결했다.
- ES_RoadLamp_002/021/025/040/082의 조명을 본체의 이동·회전에 맞췄다(002의 회전도 포함). 조명도 본체에 연결하여 다음 이동/회전/크기 변경을 따라간다.
- 잠수함·수리/탑승 마커와 정비소 구조는 현재 배치가 유지되어 별도로 옮기지 않았다. 다른 사용자 소품의 변경도 유지했다.

원본41·저장된 맵의7연결/949보존·Development 저장34·Shipping41·실제 교체 EXE41검사 통과. 새 위치의 저장·드론 상호작용과 안전 구역 정상 확인. 원본/에디터맵/Development/Shipping/활성 Build/Windows·ZipTest·ZIP 반영, 핵심52파일 해시·ZIP CRC·사용자 저장/설정 보존. CPU2논리/16.66% 제한 유지, CPU 보호 중지 없음. 전체 수동 완주는 이번에 반복하지 않았다.

근거: `Saved/Automation/Review/UserLayout20261202/completion.json`, `live-before.json`, `applied.json`, `editor-verified.json`, `layout1202-*-runtime.json`, `Package/published.json` 및 `layout1202-*-result.json`. 원본 백업은 같은 폴더 `Before`에 보존했다. 재적용 시 이 스크립트를 무조건 다시 실행하지 말고 현재 배치를 먼저 확인한다.

---

## ST-032~037 완료 · 2026-12-02 · 20261202_164605_730539

최신 활성 배포 **20261202_164605_730539**. 원본 프로젝트·에디터 모듈·Development/Shipping·활성 Build/Windows·ZipTest·ZIP을 같은 코드/에셋/UI로 반영했다. 사용자 저장·설정 보존, 핵심52파일 해시·ZIP CRC와 실제 교체 EXE 실행을 확인했다.

- 저장 위치: Blender로3.75m 단말기·큰 플로피 표지·입구 표지·드론 정비대를 제작했다. 청록색 발광과 `SAVE [E]` 안내로 어두운 곳에서도 식별한다. 정비소 바닥/벽/지붕을 넓히고 기둥 간격·소품·남쪽 입구 안내를 정리했다.
- 정비소는 몬스터 진입/추적/공격을 막는 안전 구역이다. 기존 회복 기능을 유지하고 상자 몬스터의 새 스폰 후보도 안전 구역에서 제외한다.
- 크라켄은 순찰하며 플레이어를 탐색한다. 소등·배터리 소진·실내/은신 시 시각 추적을 끊고 다른 순찰 목표로 이동한다. QTE 실패 소리는 맵 전체에서 마지막 소리 위치만 조사하며 숨은 플레이어의 실시간 위치를 받지 않는다. 정비소 소리는 무시한다.
- 드론은 정비소 정비대에서 잠수함1단계 전력을 수리한 뒤 복구할 수 있다. 기존 회수 저장은 호환한다. 일반/대시 이동속도는20% 증가(453.6/734.4cm/s, 오리발/상태 효과 적용 전).
- F8 관리자 메뉴:1/2/4배속·1분/1일 건너뛰기, 수리0~3단계, 부품/장비/회복/보급, QTE 성공/실패, 드론5종·상태이상·탈출/조타/결과 화면 체험. 메뉴를 열면 게임 시간·산소·AI·플레이어 입력을 멈추고 버튼으로 실제 게임 로직을 호출한다.

원본40검사·위협17, 앞서 드론62·수리/회복28, Development 저장34, Shipping 정비소/F8 **41검사**(추가 안전 스폰 포함)·위협17·최종 탈출21, 실제 교체 EXE41검사 통과. F8 실키 입력과 실제 CEF 회복 버튼 클릭→C++ 반영 및 시간 정지, 실제 맵의 캡슐 통로/저장/드론 접근을 확인했다. 원본·Shipping·활성 EXE의 표지와 메뉴 화면도 확인했다. 전체 수동 완주·장시간 안정성·모든 화면 비율 검사와 구분한다.

Blender6메시 총6462tri, QA 오류0·FBX 왕복 크기 확인. 지붕 ground_z9.35m 경고는 정비소 공유 원점으로 조립하는 모듈이므로 의도적으로 수용했다. 원본은 `Source/SourceArt/IntegratedCity/ServiceHub20261202/ServiceHub.blend`, 런타임 에셋은 `Content/IntegratedCity/ServiceHubFinal`. 기존 RepairBay3패키지와 승인 잠수부 모델/리그/모션·저장 ID를 보존했다.

서버 재시작으로 첫 패키지 작업이 끊겼으나 중간 산출물을 재사용해 완료했다. CPU2논리/16.66% 제한 유지, CPU 보호 중지 없음. 이전 사용자 보류의 위협 중단은 재검사로 해소했다. 원본을 재임포트하거나 통과한 드론/수리 검사를 반복하지 않았다.

실행: `C:/Users/pkt10/EscapeSeaRelease/Build/Windows/mama.exe`. ZIP: `C:/Users/pkt10/EscapeSeaRelease/이스케이프 씨.zip`.
근거: `Saved/Automation/Review/ServiceHub20261202/completion.json`, `release-runtime.json`, `hub1203-ship*-runtime.json`, `release-save-beacon.png`, `release-F8-admin.png`, `Package/published.json` 및 `hub1203-*-result.json`.

---

## ST-029~031 잠수부·손전등·도로 보급 완료 · 2026-12-02

최신 활성 배포 **20261202_000654_000719**. 바닥 가까이 멈춰도 서기 대신 승인 원본 SwimIdle을 사용한다. 일반 수영1.35배·대시1.15배 재생, 줍기 성공 후 이동하면 수영으로 즉시 전환한다. 손전등 강도18000→60000·감쇠거리32→60m·내부각25→38도·외부각48→65도. 어두운 설정의 잠수복 보조광35→75·반경360→520cm로 다리 시인성을 보강했다.

기존 고정 보급품에 도로 산소보충8개·배터리8개를 추가해 각각8→16개로 늘렸다(기존 예비 산소통은 유지). 기존 사이트 끝에 추가해 저장 ID를 보존했다. 현재 맵 도로의 평평하고 막히지 않은318개 후보 중 무작위로 배치하며 60초 주기로 같은16개 오브젝트를 재배치한다. 수거한 것도 다음 주기에 다시 나오고 위치·남은 수명은 저장/복원한다. 기존 고정 보급품에는 새 소멸 규칙을 적용하지 않았다.

원본 실제 WASD·회수·자연60초·저장 검수42개, 최종 조명 모션 촬영·에디터 연결, Development 저장34개, Shipping 동작42개·위협17개·승인 원본 회수3회·최종 탈출11개, 실제 교체 EXE 동작42개 통과. 전체 수동 완주·장시간 누수·모든 화면 비율 검수와 구분한다. 원본 에디터·Development/Shipping·활성 Build/Windows·ZipTest·ZIP 동기화 및 핵심51파일 해시·ZIP CRC·사용자 저장/설정 보존 확인. CPU 제한 유지, 보호 중지 없음.

근거: `Saved/Automation/Review/DiverComfort20261201/summary.json`, `editor-runtime.json`, `shipping-runtime.json`, `release-runtime.json`, `joint-analysis.json`, `diver120*-result.json`, `Package/published.json`. 맵·UI·설정·승인 모델/리그/애니메이션 에셋은 바꾸지 않았다.

---

## ST-028 강의자료 기반 최적화 완료 · 2026-12-01

최신 활성 배포 **20261201_200148_231709**. 화면에 최근 렌더된 회수 아이템의 부유 표현만 갱신하고, 크라켄의 지형 탐색을 최대 0.1초/수평 1m 간격으로 재사용한다. 정지 시에도 중복 지형 조회를 생략하며 새 소리·급격한 방향/위치 변화에는 즉시 다시 조회한다. 이동 충돌·공격·QTE·전역 소리 조사·효과 수명은 매 프레임 유지한다.

동일 Shipping 장면의 600 이동 단계에서 지형 조회 **1,800→300회**, 효과 300회 갱신에서 아이템 transform **10,800→600회**. 보이는 아이템 위치 오차 0.000cm, 이 검수 경로의 최대 이동 차이 66.67cm. 전체 FPS/GPU 개선율을 뜻하지 않는다.

원본 비교 검수11·위협17·에디터 연결, Development 저장34, Shipping 비교11·위협17·승인 원본 회수3회·최종 탈출11, 실제 교체 EXE 위협17 통과. 원본·Development/Shipping·활성 Build/Windows·ZipTest·ZIP 동기화 및 핵심 파일 해시·ZIP CRC·사용자 저장/설정 보존 확인. CPU 제한 유지, 보호 중지 없음. 기존 입력 120개(맵·UI·설정·승인 에셋 포함)의 해시는 유지했다.

근거: `Saved/Automation/Review/Optimization20261201/summary.json`, `editor-benchmark.json`, `shipping-benchmark.json`, `opt1201-*-result.json`, `Package/published.json`. 전체 수동 완주·장시간 메모리·모든 화면 비율·GPU 병목 측정은 이번 범위 밖이다.

---

## GitHub 오늘 UI 통합 완료 · 2026-12-01 · ST-027

최신 활성 배포 **20261201_192515_910509**. GitHub `ui-deep-sea-horror`의 오늘 커밋 `c6a9a6f50d28789ec3bc8dc0ca05c1e79a9bce42`(01:14 KST), `3316a06f77eb8e9cf771df0e33cc71d7863c7eeb`(17:12 KST)을 적용했다. UI 31개 파일 변경을 3방향 병합해 충돌 없이 통합하고 장비형 HUD·지도·인벤토리·새 글꼴·결과 영상 3개를 반영했다. LFS 이미지 17개를 SHA-256 검증했다.

기존 포획 안내·무작위 QTE 속도·저장/드론/인벤토리 브리지를 보존했다. 게임 본체·설정·맵 82개 파일은 이전 검증본과 해시가 동일하다. UI 스크립트 6개 검사(드론/탈출 24개 포함), 결과 영상의 3가지 선택·스킵·종료/오류/멈춤 대체 화면 검사, 원본 실제 화면/탈출 21개, Development 저장 34개, Shipping·실제 교체 EXE의 탈출/영상 연결 11개를 통과했다. 원본 CEF에서 승리 영상 실제 1280×720 재생 로그와 프레임을 확인했다.

원본 에디터 UI·Development/Shipping·활성 EXE/ZipTest/ZIP을 동기화했다. 배포 핵심 51파일 해시·ZIP CRC·사용자 저장/설정 보존 확인. CPU 제한 유지, CPU 보호 중지 없음. 패키징 중 삭제된 글꼴의 오래된 RuntimeDependencies 복사 재시도를 중지하고 UE 5.7의 `-NoUBTMakefiles`로 의존 파일 목록을 갱신해 해결했다. 이전 파일을 다시 설치하지 않았다.

근거: `Saved/Automation/Review/GitHubUI20261201/integration.json`, `ui1201-*-result.json`, `Package/published.json`. UI 복구 사본은 `GitHubUI20261201/Before/Content/UI`다. 전체 수동 완주·장시간 성능·모든 화면 비율 검수는 이번에 반복하지 않았다.

---

# 현재 진행 · 2026-12-01

ST-027 진행 중: GitHub ui-deep-sea-horror의 오늘 커밋 c6a9a6f·3316a06을 내려받아 UI 31개 파일 변경을 통합했다. 기존 로컬 변경과 3방향 병합 충돌 0, LFS 이미지 17개 검증, 비 UI 소스/설정/맵 82파일 해시 유지. UI 스크립트 검사 통과, 실제 화면·결과 영상 및 배포 검증 중. 기존 활성 배포는 20261130_223704_694771이며 아직 교체 전이다.

---

## 이전 완료 요약

# 현재 진행 · 2026-11-30

최신 활성 배포는 **20261130_223704_694771**다. 원본 에디터·Development/Shipping·활성 Build/Windows·ZipTest·ZIP·PackageBuild가 같은 최종 소스/에셋/UI를 사용한다. 사용자 저장·설정 보존과 ZIP CRC·핵심 43파일 해시를 확인하고 실제 교체한 Shipping의 탈출 연결까지 검사했다.

- ST-022: 실시간 출항·포획·조타·해제/상승 컷신의 카메라·전용 조명·높이·촉수/셔터 동작·선체 방향·해치 동반 이동 개선. 순회 크라켄과 컷신 크라켄 중복 표시 방지/리셋 복원. 탈출 로직 19개 및 실제 렌더 연결 통과.
- ST-023: 잠수함 중앙 정렬, 남쪽 셔터 5m 개방, 탱크랙 후면 이동. 원본 저장/재로드와 측면·둘레·남쪽 10개 구간 실제 이동 통과. 수리/회복 28개·저장 34개 유지.
- ST-024: GitHub ui-deep-sea-horror `79acbcc278b6946f3732d1763c464f97f0e07805` 통합. 원본 UI 충돌 없음, LFS 이미지 10개 해시/글꼴/참조 파일·UI 스크립트·실제 화면 확인.
- ST-025: 가시선이 열린 플레이어 손전등에 최대 48m 관심, 소등·빈 배터리·숨기·안전 구역 유지. 크라켄은 회수 실패 소리를 거리 제한 없이 조사하고 연속 이동 후 순회 복귀.
- ST-026: 회수 QTE 시도별 0.75~1.55배 무작위 속도, 한 시도 중 고정. 실제 속도 다양성·실패 소리/재시도 및 Shipping 원본 회수 3회 통과.

전체 수동 완주·실제 청취·모든 모달/화면 비율·장시간 누수 검수는 기존 잔여 항목으로 유지한다. 이번 검수는 변경 구간 중심이며 전체 수동 완주로 표시하지 않는다.

---

## 이전 진행 요약


진행 중: ST-022~026 최종 탈출 컷신·정비소 자유 이동·GitHub 새 UI·몬스터 빛/소리 반응·무작위 QTE. 원본 구현, 이동 10구간/탈출 연결/위협 17검사/기존 탈출 17검사 통과. 최종 패키징·활성 배포 검증 대기. 기존 배포 버전은 아래와 같으며 완료로 표시하지 않는다.

최신 활성 배포는 **20261129_204034_059515**다. 원본 에디터·Development/Shipping·Build/Windows·ZipTest·ZIP·PackageBuild/Package/Windows가 같은 소스다. 기획은 GAME_DESIGN.md, 구현 기능은 FEATURES.md, 검사 근거는 TEST_RESULTS.md·REVIEW_REPORT.md, 남은 검수는 FINAL_REVIEW_TODO.md다.

- ST-020: 시작/사망 화면에서 최근10개 기록과 최신 자동/잠수함 저장을 시간(초)·지역·수리 단계로 선택한다. 저장이 없으면 안내와 ‘처음부터 다시 시작’ 버튼을 표시한다. 기존 저장 호환·잘못된 선택 거부·빠른 연속 저장 순서 검사 완료.
- ST-021: 잠수함/부착 부품/수리·승선 표식18개를 정비소 내부로350cm 이동했다. 입구 여유350cm 증가, 내부 경계·태그·저장/재로드·선체 기준 SAVE 확인. SavePointSelection/submarine-inset.json을 기준으로 재적용하지 않는다.
- ST-016~019: 건물 앞 근접/복귀 카메라·3m 이내 몸체 가림 제거, 정비소/부속 서쪽18m 이동·컨테이너3개·고립 테트라포드5개 정리, 어두운 기본 밝기/관리자 선택·손전등 강화·정비소 자원 회복 완료. select 팝업 종료는 라디오로 수정했다.
- ST-001~015: 저장/화물/AI/모션/동굴 복귀/과거 시계 복원/미니맵 안정화 완료 근거 유지. 승인 모델·리그·원본 모션은 보존했다.

이번 Development+Shipping 패키징138.85초/성공/원본97파일 불변. 패키지 저장34개·Shipping 수리/회복/감지·에디터 연결·활성 핵심27파일/ZIP CRC/사용자 저장 보존·실제 교체 EXE 실행 모두 통과. 기능만 추가했던 이전 배포 대기 상태는 해소됐다.

GitHub 대상은 이전과 동일한 kimyubin0717/escapeSea의 main이다. 모델·리깅·모션 원본과 임포트 에셋을 포함한 전체 프로젝트를 Git LFS로 올리고 새 버전 태그를 만든다. Saved/Intermediate/DerivedDataCache/생성 Binaries/개인 저장/임시·촬영 자료/_Archive는 제외한다. 최종 업로드 커밋·태그는 GitHub 영수증이 기준이다.

남은 검수: 수동 전체 완주, 실제 청취, 재접속/사망 선택 UI의 별도 클릭 투어, 모든 화면/해상도·울트라와이드, 긴 벽 회전/동굴 귀환 수동 투어, 장시간 메모리/재시작. 이전 정상 자원 자동363.36초/승리와 단계별 직접 조작을 수동 전체 완주로 표시하지 않는다. 영상 촬영·합성은 재요청 전 중지다.
