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
