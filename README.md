# mama · 현재 작업 안내

## `ui-deep-sea-horror` 브랜치(PR #1) 변경 내용 (김태희, 2026-12-08 갱신)

PR #1의 예전 작업을 `main`(27be866) 기준으로 다시 맞추고, 1인칭 시점과 시작 영상을 더했습니다. 이 브랜치의 파일 내용은 `main` + 아래 커밋들과 같습니다(예전 PR #1 커밋은 병합 기록으로만 남아 있음). **Unreal이 없는 환경에서 작업해 빌드·플레이 확인을 하지 못했습니다.** 빌드 후 아래 [확인 부탁](#확인-부탁)을 봐 주세요.

| 커밋 | 내용 | 바뀐 곳 |
|---|---|---|
| 6ff3b52 | UI 소품: 목표판·시계·전구 띠·조타 단추·드론 조종기 (PR #1을 main 위로 옮김) | `Content/UI` (이미지 6개, `theme.css`, `drone.js`, `menu.js`) |
| d0e851b | 1인칭 시점 추가 | `Source/mama` 3개 파일, `Content/UI/scripts` 2개 파일 |
| (이번 커밋) | 시작 영상 | `Content/UI/videos/opening.webm`, `scripts/opening.js`, `index.html`, `theme.css` |

`drone.js`는 main의 운전석 출항·포획 문구를 그대로 두고 단추 모양만 바꿨습니다.

### 1인칭 시점

| 키 | 동작 |
|---|---|
| `C` | 1인칭 ↔ 3인칭 (새로 추가) |
| `V` | 3인칭에서는 기울어진 시점 ↔ 탑뷰 (기존과 같음), 1인칭에서는 3인칭으로 돌아감 |

- 1인칭 카메라: 스프링 암 길이 0, 머리 높이 `TargetOffset Z 70`, 화면 폭 `FOV 85`, 마우스로 위아래 ±80°.
- 몸과 손전등 모델은 기존 근접 판정(카메라가 300 안쪽이면 `SetOwnerNoSee`)으로 숨깁니다. 숨긴 몸이 손전등 빛을 가리지 않도록 1인칭에서는 몸의 그림자를 끕니다.
- 손전등은 1인칭에서 시선 방향을 비춥니다.
- 시작 시점은 지금처럼 3인칭이라 기존 테스트(시작 시점, V 전환, 카메라 각도·거리)에는 영향이 없도록 했습니다.

**몸을 쓰는 동작 중에는 잠깐 3인칭**으로 보여 줍니다. 1인칭 팔 모델이 없어서, 1인칭에서는 줍기 같은 동작이 보이지 않기 때문입니다. 동작이 끝나고 0.35초 뒤 1인칭으로 돌아옵니다.

| 상황 (판정 조건) | 화면 |
|---|---|
| 이동·탐색 | 1인칭 |
| 줍기·설치 등 `PlayAction` 동작 (`ActionRemaining > 0`) | 3인칭 |
| 회수 타이밍 판정 (`SalvageSite != INDEX_NONE`) | 3인칭 |
| 잠수함 수리 (`RepairSite != INDEX_NONE`) | 3인칭 |
| 은신 (`bHidden`) | 3인칭 (해초 속에서 화면이 막히는 것도 막음) |
| 피격 (`Hit` 동작) | 1인칭 유지 |
| 사망·결과 (`bEnded`) | 3인칭 |

코드: `AAbyssDiver::ToggleFirstPerson`, `ShowFirstPerson`, `Tick` 앞부분 (`AbyssDiver.cpp`), `C` 키는 `AbyssController.cpp`의 `PlayerTick`.

### 확인 부탁

1. 에디터 모듈 빌드가 오류 없이 되는지
2. 1인칭에서 머리 높이(70)가 수영 자세에 맞는지, 몸이 화면을 가리지 않는지
3. 줍기·수리·은신 때 3인칭 전환과 복귀가 어색하지 않은지
4. 드론 유인 지점 지정(`X` 후 클릭)이 1인칭에서도 되는지
5. 새 잠수 시작 때 시작 영상이 게임 안(CEF)에서 재생되고 SPACE로 건너뛰어지는지
6. 기존 자동 테스트가 그대로 통과하는지

### 시작 영상

- 시작 화면에서 **새 잠수 시작**을 누르면 46초 영상(`videos/opening.webm`, 1280×720 VP9, 소리 없음)이 먼저 나오고, 끝나면 원래대로 `new`를 보냅니다.
- `SPACE`·`Enter`·`ESC` 또는 오른쪽 아래 단추로 건너뜁니다. 이어하기·저장 불러오기·`R` 다시 시작에는 나오지 않습니다.
- 재생할 수 없으면(파일 없음, 코덱 미지원, 2초 안에 시작 못 함) 바로 게임을 시작합니다.
- 결과 영상(`ending-*.webm`)과 같은 자리·같은 방식이고, C++ 변경은 없습니다. `opening.js`가 `runtime.js`의 `menuAction`을 감쌉니다.
- 브라우저에서 `index.html?runtime=1`로 시험: 재생 시작, SPACE 건너뛰기 후 `new` 1회, 끝까지 재생 후 `new`, 이어하기는 영상 없이 `continue` — 모두 통과.

---

## 다운로드 및 개발 환경

게임만 플레이하려면 **[최신 Windows 실행용 ZIP 다운로드](https://github.com/kimyubin0717/escapeSea/releases/latest/download/EscapeSea-Windows-20261204.zip)** 를 선택하세요. 언리얼 엔진과 프로젝트 원본은 필요 없습니다.

1. `EscapeSea-Windows-20261204.zip`(약 1.35GB)을 다운로드합니다.
2. ZIP 전체를 압축 해제하고, 폴더 안의 `mama.exe`를 실행합니다. EXE만 따로 옮기면 실행되지 않습니다.
3. 실행용 배포의 버전·검증 범위는 [Releases](https://github.com/kimyubin0717/escapeSea/releases/latest)를 확인하세요. 압축 해제와 다운로드 파일 보관에 합계 약 4GB 이상의 여유 공간을 권장합니다.

개발용 원본은 이 저장소의 `mama.uproject`, `Source`, `Content`, `Config`, `Build`, `Tools`와 제작 원본 `Source/SourceArt`에 있습니다. Unreal Engine **5.7**, Visual Studio의 C++ 게임 개발 도구, **Git LFS**가 필요합니다.

```powershell
git lfs install
git clone https://github.com/kimyubin0717/escapeSea.git
cd escapeSea
git lfs pull
```

`mama.uproject`에서 프로젝트 파일을 생성하고 에디터 모듈을 빌드한 뒤 엽니다. GitHub의 `Code > Download ZIP` 대신 위 명령을 사용해야 대용량 LFS 에셋을 받을 수 있습니다. 엔진 설치본, 재생성 가능한 캐시·빌드 산출물, 개인 저장/설정 및 `_Archive`의 옛 백업은 저장소에서 제외합니다.

Unreal Engine 5.7 해저 탐험 게임이다. `mama.uproject` 또는 `Play Abyss.cmd`로 연다.

| 필요한 정보 | 읽을 파일 |
|---|---|
| 전체 안정화 현재 상태·재개 | [PROGRESS.md](PROGRESS.md) |
| 공통 기획·시스템 연결 | [GAME_DESIGN.md](GAME_DESIGN.md), [SYSTEM_MAP.md](SYSTEM_MAP.md) |
| 문제·실제 검사·담당 잠금 | [ISSUES.md](ISSUES.md), [TEST_RESULTS.md](TEST_RESULTS.md), [WORK_LOCKS.md](WORK_LOCKS.md) |
| 에셋 보존·검수 근거 | [ASSET_REGISTRY.md](ASSET_REGISTRY.md) |
| 현재 할 일과 완료 체크 | [FINAL_REVIEW_TODO.md](FINAL_REVIEW_TODO.md) |
| 요청 파트의 수정 위치 | [PARTS.md](PARTS.md) |
| 현재 수정·검수 결과와 CPU/메모리 | [REVIEW_REPORT.md](REVIEW_REPORT.md) |
| 공통 AI 작업 규칙 | [AGENTS.md](AGENTS.md) |

기본 맵은 `Harbor_Mk2`, 런타임 코드는 `Source/mama`, 실제 UI는 `Content/UI`다. `Source/SourceArt`는 제작 원본이며 일반 코드 검색에서 제외한다.

모든 AI의 원본 수정·에디터 및 배포 즉시 반영 규칙은 [LIVE_PROJECT_RULES.md](LIVE_PROJECT_RULES.md)를 따른다. Codex·Claude·Gemini·Cursor·Copilot 진입 지침에 같은 규칙을 연결했다.

## 보관 자료

촬영 컷·완성/중간 영상·과거 로그·날짜별 작업 이력·구형 UI/게임 코드·백업은 `_Archive/20261129_cleanup/` 한곳에 이동했다. 삭제하지 않았다. 이동 기록은 해당 보관소의 `MOVE_MANIFEST.json`에 있으나 일반 개발에서는 보관소와 명세를 열지 않는다. 사용자가 보관 자료 확인/복원을 명시한 경우만 정확한 파일에 한정해 접근한다.

최초 정리와 완료 이미지167개 보관 이후, 이번 안정화에서 구형 문서·도구5개와 완료 검수 이미지174개(약128MiB)를 추가 보관했다. 현재 기획·진행·검증 문서와 필요한 정확한 증거만 읽는다. 정리 명세는 `Saved/Automation/Review/Stabilization/document-organization.json`과 `completed-media-organization.json`이다. 코드·활성 에셋·설정·사용자 SaveGames·사용 중 빌드/캐시는 유지했다. `AGENTS.md`와 다른 AI별 지침/제외 설정에도 같은 보관 정책을 적용했다. 파일 접근 제외 설정은 운영체제 수준의 접근 차단과 같지 않다.

영상 촬영·합성은 재요청 전 중지 상태다. 과거 중지 문서 대신 현재 `FINAL_REVIEW_TODO.md`와 `REVIEW_REPORT.md`를 따른다.

현재 구현 기능 전체: [FEATURES.md](FEATURES.md). 새 기능의 검수·배포 진행은 PROGRESS.md를 따른다.
