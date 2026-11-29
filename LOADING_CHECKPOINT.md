# 첫 시작 로딩·잠수함 중간 저장 · 2026-11-28

## 적용한 동작

첫 게임 맵과 다시 시작하는 맵을 읽는 동안 Unreal MoviePlayer의 별도 로딩 화면을 표시한다. `Escape Sea` 제목·회전 표시·한국어 안내를 사용하며, 로딩이 끝나지 않은 상태에서 임의의 시간이나 가짜 진행률로 완료 처리하지 않는다. 맵 로딩 다음에는 기본 Slate 화면을 유지하고, 게임 모드 초기화 완료 및 HTML의 첫 상태 표시 후 `ABYSS_UI_PRESENTED` 응답을 받으면 닫는다. 준비 중에는 플레이어 입력·월드 진행·자원 소모를 멈춘다.

HTML 로딩 오류 또는 30초간 첫 화면 응답이 없는 경우 다시 불러오기·게임 종료 버튼을 표시한다. 30초는 성공 처리 시간이 아니라 복구 선택지를 표시하는 기준이다. 이 기능이 맵 크래시나 엔진 로딩 교착 자체를 고쳤다고 판단하지 않는다. 실제 로딩 표시·복구 흐름 확인은 보류했다.

잠수함 옆에 기존 기본 메시를 재사용한 청록색 `SAVE` 지점을 표시한다. 다른 상호작용과 겹치지 않는 근처 바닥을 골라 생성하며 맵·모델 파일은 편집하지 않는다. 1.6m 안에서 벽에 가리지 않은 상태로 `[E]`를 누르면 현재 위치·자원·장비·부품·수리·상자 사용 여부·드론 선택과 쿨다운 등 기존 저장 형식의 진행 상태를 별도 슬롯에 기록한다. 수리·회수·탈출 연출·선택 창·메뉴 중에는 수동 저장하지 않는다.

- **이어하기**: 기존 최근 자동 저장을 불러온다.
- **잠수함 저장 불러오기**: 플레이어가 `SAVE` 지점에서 기록한 상태를 불러온다. 저장이 없으면 비활성 상태다.

현재 활성 도시의 자동 저장은 `Saved/SaveGames/AbyssCityRun.json`, 수동 저장은 `Saved/SaveGames/AbyssCityCheckpoint.json`이다. 자동 저장은 수동 슬롯을 덮어쓰지 않는다. 수동 저장은 임시 파일을 먼저 쓰고, 기존 파일이 있으면 `.bak` 사본을 만든 뒤 교체한다. 쓰기 실패는 성공으로 알리지 않으며 기존 저장의 복원을 시도한다. 현재 플레이 저장 파일을 변환·삭제하거나 테스트 데이터로 쓰지 않았다.

## 변경 범위와 AI 활용

이번 직접 변경에는 `시작 로딩·잠수함 중간 저장 구현`이라는 AI 출처 시작·끝 주석을 추가했다. 기존 코드 전체의 출처나 프로젝트 전체 AI·외부 코드 비율은 판정하지 않는다.

- `Source/mama/mama.cpp`, `mama.Build.cs`: MoviePlayer 준비 이벤트와 의존성.
- `Source/mama/Private/UI/AbyssLoadingScreen.h/.cpp`: 공용 기본 로딩 화면.
- `Public/UI/AbyssUIComponent.h`, `Private/UI/AbyssUIComponent.cpp`, `AbyssUIState.cpp`, `AbyssUIActions.cpp`: 초기 UI 표시 확인·오류 복구·중간 저장 메뉴 연결.
- `Public/Game/AbyssGameMode.h`, `Private/Game/AbyssGameMode.cpp`, `AbyssCheckpoint.cpp`: 준비 상태·저장 지점·저장 상호작용.
- `Private/Characters/AbyssDiver.cpp`, `Private/Player/AbyssController.cpp`, `Private/UI/AbyssHUD.cpp`: 준비 중 입력 차단·기본 저장 안내.
- `Public/Save/AbyssSaveService.h`, `Private/Save/AbyssSaveService.cpp`: 자동·수동 슬롯 분리, 임시 파일·백업, 저장 버전 검증.
- `Content/UI/scripts/menu.js`, `runtime.js`, `Content/UI/styles/menu.css`: 별도 불러오기 버튼·첫 프레임 응답·메뉴 공간 조정.
- `Private/Tests/AbyssCheckpointTest.cpp`, `AbyssSmokeTest.cpp`, `Tools/test_runtime.cjs`, `test_checkpoint_menu.cjs`: 추후 실행할 검사 준비.

`Public/`·`Private/`는 `Source/mama` 기준이다.

## 반영·검증 상태

최신 대조(2026-11-28): 아래 미실행 문구는 최초 작성 당시 기록이다. 이후 `light-checkpoint` 17개와 `test_runtime.cjs`, `test_checkpoint_menu.cjs`가 통과했고 실제 로딩→메뉴→새 게임을 확인했다. 저장 지점까지의 직접 이동·E 저장·재실행 복원과 로딩 실패/재시도 매트릭스는 아직 남아 있다. [FINAL_REVIEW_TODO.md](FINAL_REVIEW_TODO.md) 최상단이 현재 기준이며 이번 대조에서 검사를 새로 실행하지 않았다.

`Tools/BuildMama.py`로 컴파일하고 실행 모듈을 설치했다. 로그는 `C:/Users/pkt10/loading-checkpoint-build.log`다. 사용자 지시에 따라 아래 새 검사와 실제 플레이·시각 검수는 **실행하지 않았다**. 이전 드론 검사 통과 기록을 이번 기능 검증으로 대체하지 않는다.

검증 요청 후 실행할 항목:

1. `node Tools/test_runtime.cjs`: 첫 프레임 전 로딩 유지·한 번만 완료 응답·중간 저장 메뉴 갱신·불러오기 명령.
2. `node Tools/test_checkpoint_menu.cjs`: 저장 유무별 버튼·독립 슬롯·HTML 미리보기 구분.
3. 게임의 `-AbyssSmokeTest -AbyssCheckpointCheck -nullrhi -unattended -nosound` 실행: 저장 지점·거리·벽·진행 중 차단, 슬롯 분리, 상태·드론 복원, 파일 교체·임시 쓰기 실패. 테스트는 `Saved/Automation/Checkpoint`만 사용하도록 격리했다.
4. 실제 렌더 실행: 첫 시작·재시작의 로딩 연결, 글자·회전 표시·입력, UI 오류 복구, 잠수함 저장 지점 접근과 안내, 수동 저장 후 자동 저장·게임 재실행·불러오기.

전체 게임의 성능·로딩 실패 재현·난이도·모델 검수는 [FINAL_REVIEW_TODO.md](FINAL_REVIEW_TODO.md)에 남아 있다.
