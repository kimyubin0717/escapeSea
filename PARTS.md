# mama 작업 파트 · 현재 경로만 사용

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
