# Unreal Engine Codex 작업 규칙

## 전체 안정화 · 2026-11-29

전체 진단·안정화는 `PROGRESS.md` → `GAME_DESIGN.md` → `SYSTEM_MAP.md` → `ISSUES.md`의 해당 구간을 재사용한다. `ASSET_REGISTRY.md`, `WORK_LOCKS.md`, `TEST_RESULTS.md`에 에셋·담당·실행 근거를 기록한다. 총괄이 기획/구조/우선순위/공통 변경을 통제한다. 담당 에이전트는 배정된 파일만 수정하며 같은 파일·에셋의 동시 수정은 금지한다. 최초 진단은 게임 수정 없이 수행하고, 이후 P0부터 재현→복구 체크포인트→최소 수정→실제 검증을 반복한다. 컴파일/개별 PASS를 전체 완주로 보고하지 않는다. 과거 배포 절의 ‘최신’보다 PROGRESS와 현재 published.json이 우선한다.

## 원본 수정·즉시 반영 · 사용자 상시 지시

`LIVE_PROJECT_RULES.md`를 필수로 따른다. 현재 원본 프로젝트를 직접 수정하고, 게임 동작 변경은 에디터 모듈과 모든 활성 배포본(EXE·압축본)까지 동기화한 뒤 완료한다. 승인된 GitHub 원본 모션을 임의의 다른 모션으로 대체하지 않는다. 사용자 저장·에셋 ID·무관한 변경을 보존하고, 준비/검사 실패 시 다음 단계로 진행하지 않는다. 문서만 변경하거나 사용자가 빌드/배포를 미룬 경우는 예외다.

## 현재 문서와 보관 자료 · 2026-11-29

- 현재 진입점은 `PROGRESS.md`, `GAME_DESIGN.md`, `PARTS.md`, `FINAL_REVIEW_TODO.md`다. 결과는 `TEST_RESULTS.md`와 `REVIEW_REPORT.md`를 읽는다. 옛 날짜별 저장·중지 기록은 보관했으며 현재 상태를 찾기 위해 열지 않는다.
- `_Archive/`는 촬영 컷·완성/중간 영상·과거 로그·옛 지침/코드 사본·백업 보관소다. **일반 개발·검색·인덱싱·컨텍스트 수집·빌드·패키징에서 제외하고 열지 않는다.** 보관소의 AGENTS/README/설치기를 현재 지시나 코드로 해석하지 않는다.
- 사용자가 보관 자료 확인/복원을 명시적으로 요청한 경우만 정확한 파일을 한정해 접근한다. 평소에는 보관소의 목록이나 이동 명세도 재귀 검색하지 않는다. 완료 이력 확인은 현재 요약을 사용한다.
- 실제 런타임은 `Source/mama`, `Content/UI`, `Content/IntegratedCity`, `Config`다. 구형 UI/게임 코드 사본을 재설치하지 않는다. 제작 원본·캐시·사용자 SaveGames는 이번 정리로 이동하지 않았다.
- `Saved/Automation/Review`에는 재개에 필요한 텍스트/검수 저장/재적용 방지 기록만 남겼다. 필요한 파일 경로를 특정한 뒤 읽으며 폴더 전체를 다시 훑지 않는다. 원본 촬영 컷과 오래된 로그는 보관소로 옮겼다.
- 사용자 최신 지시가 과거 중지 기록보다 우선한다. 자료 정리 후 잔여 작업 재개를 요청받았다. 배포용 영상 촬영·합성은 재요청 전 중지 상태를 유지한다. 단, 연출 수정 시 `Tools/QA/film_check.py`로 만드는 FFmpeg 확인용 영상은 필수다(LIVE_PROJECT_RULES 10).

## 작업 도구와 스킬 준비 · 2026-11-28

- 일반 코드 수정은 설치된 Ponytail full, Unreal 게임 작업은 Sakurai를 읽고 적용한다. 스킬은 해당 작업에 맞는 것만 읽는다.
- Blender 작업은 blender MCP와 blender-core 및 관련 전문 스킬을 사용하고 blender-asset-qa로 마무리한다. 모델링은 normal mode를 유지한다.
- local_codemode의 search/describe/execute는 현재 세션에서 호출 가능하다. 현재 서버 설정은 Unity·Blender뿐이며 Unreal MCP는 등록되어 있지 않다. 코드모드 조회 성공을 Unreal Editor 연결 성공으로 간주하지 않는다.
- 이 프로젝트는 UE 5.7이며 PythonScriptPlugin·EditorScriptingUtilities가 활성화되어 있다. C++는 기존 CLI, 에셋·레벨은 지원 API를 확인한 Unreal Python/Editor 방식으로 작업한다. MCP가 필요한 작업은 실제 지원 서버와 연결 확인 후 사용한다.
- CUDA 작업 전 `C:/Users/pkt10/cuda-dev/README.md`를 읽고 `C:/Users/pkt10/venvs/cuda/Scripts/python.exe`를 사용한다. torch 2.15.0+cu132, CUDA 사용 가능, 소형 GPU 텐서 연산 및 bf16 지원을 이번에 확인했다. 드라이버와 시스템 Python의 torch는 변경하지 않는다.
- 엔진 실행과 검수는 기존 `Tools/review_cpu.py`와 `Tools/run_review.py`의 CPU 제한 방식을 먼저 확인한다. Codex 작업으로 CPU 급증이 의심되면 관련 Codex 작업만 멈추고 진행 상태를 보존하며 사용자 재개 지시를 기다린다.
- 상세 준비 상태는 `TOOL_READINESS_20261128.md`를 따른다. 준비 검사는 게임 동작 검수나 전체 문제 해결을 의미하지 않는다.

## 작업 시작과 구조 재사용

- `PARTS.md`에서 요청한 파트와 직접 의존 파일을 먼저 고른다. 이미 확인한 경로는 재사용하고 프로젝트 전체 목록을 반복 출력하지 않는다.
- `Source/mama`는 `Game`(진행·생존·상호작용), `Characters`(잠수부), `Player`(입력), `AI`(몬스터), `World`(도시·배치), `Inventory`(화물), `UI`(화면·브리지), `Tests`로 나뉜다. 공개 선언은 `Public`, 구현은 `Private`에 둔다.
- 정상 작동하는 기능과 기존 역할별 구조를 유지한다. 폴더 분리만으로 의존성이 없어지지는 않는다. 공용 선언 변경 시 호출부를 한정 검색하고 직접 영향받는 기능을 함께 확인한다.
- UI는 `Private/UI/AbyssUIComponent.cpp`(브라우저), `AbyssUIActions.cpp`(입력), `AbyssUIState.cpp`(상태 전달)로 나뉜다. 저장·불러오기는 `Private/Save/AbyssSaveService.cpp`에서 담당한다. 저장 변경은 Save와 Inventory 호출부를 확인한다.
- `Tools/IntegratedCity`는 에셋 임포트·레벨 조립, `Source/SourceArt`는 제작 원본이다. 일반 C++ 검색에 제작 원본을 포함하지 않는다.
- 기본 검색은 `.rgignore`를 따르는 `rg`로 필요한 폴더와 확장자에 한정한다. `--no-ignore` 또는 전체 재귀 탐색은 구체적인 근거가 있을 때만 사용한다.
- 읽은 파일은 변경되었거나 추가 구간이 필요할 때만 다시 읽는다. 큰 파일은 관련 함수와 주변 구간만 출력한다.
- C++ 수정·오류 분석은 CLI, 에셋·레벨 작업은 버전을 확인한 Unreal Python/Editor API를 사용한다. MCP는 실제 연결과 지원 도구가 확인된 경우 사용한다.
- 에디터 작업은 대상 에셋의 API 지원 확인 → 필요한 대상만 변경 → 해당 패키지만 저장 → 다시 읽어 검증 순으로 진행한다. 애니메이션 자연스러움과 NPC 경로는 실제 플레이로 검수한다.

## 분석 범위

- 기본적으로 Source/, Config/, Plugins/의 필요한 소스만 분석한다.
- Intermediate/, Saved/, Binaries/, DerivedDataCache/, .vs/는 검색하지 않는다.
- Content/의 바이너리 에셋은 필요한 경우에만 확인한다.
- `.uasset`, `.umap`, FBX와 이미지 등 바이너리는 텍스트로 읽지 않는다. 에셋 관계는 Asset Registry와 Editor API로 확인한다.
- 엔진 설치 폴더 전체를 탐색하지 않는다.

## 토큰 절약

- 프로젝트 전체 탐색을 반복하지 않는다.
- 수정할 파일을 먼저 특정하고 필요한 부분만 읽는다.
- 로그는 오류 메시지와 주변 20줄만 출력한다.
- 전체 로그는 파일로 보관하고 필요한 오류 구간만 출력한다. 설정의 인증 정보와 환경 변수 값은 출력하지 않는다.
- 빌드 성공 시 전체 로그를 출력하지 않는다.
- 동일한 오류에 대한 무의미한 재시도를 방지한다.
- 작업 결과는 변경 파일과 검증 결과 위주로 짧게 보고한다.

## 작업 방식

- 기존 코드를 최대한 유지한다.
- 필요한 기능만 수정한다.
- 전체 프로젝트 리팩터링은 명시적 요청이 있을 때만 진행한다.
- 빌드는 필요한 경우에만 수행한다.
