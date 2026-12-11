## 시작 영상 검수 · ST-047 · 2026-12-08

GitHub2595e95의 Content/UI/scripts/opening.js는 runtime.js 다음에 로드한다. 새 잠수 버튼만46초 원본 영상 재생 후new를 보내고, SPACE/Enter/ESC·클릭 건너뛰기와 오류/초기 재생 정체 시에도new를1회 보낸다. 이전 영상의 뒤늦은 이벤트는 현재 영상에 영향을 주지 않게 보완했다. `node Tools/test_opening_ui.cjs`로 해당 경계를 확인한다.

`manual <label> --background --cef-debug`는 검수용 RenderOffscreen·unattended 실행이다. C:/Users/pkt10/EscapeSeaFinale20261208/Opening/native_review.cjs는 실제 CEF 새 잠수 버튼·SPACE 건너뛰기·46초 자연 완료·월드 정지·new1회를 확인하고 정상 quit으로 끝낸다. 진단 포트는 테스트 실행에만 사용한다. 일반 실행/Shipping 후반 검수는 진단 포트 없이 별도 확인한다.

## 후반 영상 연결 검수 · ST-046 · 2026-12-08

`python Tools/run_review.py repairsense <label> --finale --shots-only`는 기존 출항/포획/조타/재시도/탈출 검사에 공격1회·원본 KR_Grab 반복·수영 복귀·엔딩 직전 암전·재시작 페이드 해제를 포함한다(25항목). `--package --shipping`과 활성 EXE용 `--release`를 지원한다.

`--film`을 추가하면 실제 화면을 약8Hz로 기록하고 FinaleReview/runtime.json의 film_frames에 게임 시간·카메라·페이드·클립/반복 여부를 남긴다. 재생과 결과 화면을 확인하기 위해 검수의 승리 대기만8.4초로 늘린다. 일반 실행에는 이 기록을 하지 않는다. FFmpeg 전후 영상과 원본 백업은 C:/Users/pkt10/EscapeSeaFinale20261208. 전체 수동 완주/모든 프레임 품질 보증과 구분한다.

## 1인칭 시점 국소 검수 · ST-045 · 2026-12-08

`python Tools/run_review.py repairsense <label> --first-person`은 실제 컨트롤러 C/V 입력과 렌더링 중인 잠수부 Tick을 통해 1인칭 카메라·상하80도·FOV85·몸/손전등 메시 숨김·손전등 방향을 확인한다. 줍기/설치/은신/수리/회수/사망 상태에서 임시3인칭과0.35초 복귀 대기를 검사하며 피격은1인칭을 유지한다. 상태는 격리된 검수에서 준비하며 전체 수동 플레이와 구분한다. 메뉴/인벤토리 중 C 차단과 V/C 복귀도 검사한다.

Shipping은 `--package --shipping`, 활성 EXE는 `--release`를 추가한다. fresh `FirstPersonReview/runtime.json`과3개의 실제 게임 화면 PNG를 기록한다. CPU 제한·저장 격리·RenderOffscreen을 유지한다. 기존 저장/탈출 회귀는 `checkpoint`, `repairsense --finale --shots-only`로 한정한다.

## QTE 변화·탐색 UI 최적화 검수 · ST-042 · 2026-12-04

`node Tools/test_runtime.cjs`는 1,024회 QTE 위치/속도 변화, 임의 성공 구간의 보상 판정, 게이지 30Hz 갱신 중 카드 DOM 유지 여부를 검사한다. `python Tools/run_review.py repairsense <label> --threat`는 실제 게임 Interact의 연속32시도에서 위치 최소18%p·속도 최소0.3배 변화와 실패 소음/보상 보존을 검사한다. 속도는 시도 안에서 일정하다. 성공 구간은20~72%, 기본 폭17%이며, 구간 폭 설정이 달라져도 오른쪽 경계를 넘지 않는다.

`python Tools/run_review.py repairsense <label> --optimization`에 방문 기록과 근처 건물 UI의 기존/최적화 결과 비교8개를 추가했다. 빈 기록·미방문 방·보급함 열림/닫힘/혼합·복원·50m 경계와 이름/순서를 확인하고, 실제23개 방 전체 방문 조건에서 각 함수200회 시간을 `OptimizationReview/runtime.json`의 `ui_cpu`에 기록한다. 함수 시간은 전체 FPS나 메모리 누수 해결을 의미하지 않는다. `--package --shipping` 및 활성 배포 확인용 `--release`를 지원한다.

## 상태 일관성·중단 복구 검수 · ST-041 · 2026-12-03

`python Tools/run_review.py consistency <label>`은 실제 게임 메서드로61개 검사를 실행한다. 사망/종료 중복, 수리·회수·추격/공격 정리, 종료 후 늦은 출항/조타/스킵, 보상 중복, 거리/시간 경계, 사망/수리/획득 이벤트 순서, 정상 수리와 관리자 단계의 공통 결과, 손상된 저장의 commit 거부,12회 드론 포함 복원을 검사한다. `--package --logic-only`는 Development, `--package --shipping`은 fresh JSON을 확인하며 활성 교체 뒤에는 `--release`를 붙인다. Shipping은 로직 검수로UI 준비를 우회하므로 시각 검수를 별도 실행해야 한다.

`node Tools/QA/consistency_lifecycle_review.cjs <label>`은 실제UI 브리지로 새 게임→일시정지→OpenLevel 재시작2회→종료를 수행한다. 관리자나 게임 상태 주입을 사용하지 않는다. 전체 수동 완주가 아니다. `manual` 모드와 CPU/저장 격리를 사용한다.

실제 렌더 모드의 `--fhd --fps144`는1920×1080 및144FPS 상한을 요청한다. `--fhd`는UE5.7의 작업 영역 축소를 막는 `-ForceRes`도 사용한다. `--consistency-debug`는 검수에서만 청록 모델bounds·초록 이동 검사체·빨강 공격 거리/높이·노랑 적/플레이어 기준선을 그린다. 크라켄 전용 이동 경로의 검사체는 초록 표시 대상에서 제외한다. 공격 실린더는 거리/높이 조건이며 시야·쿨다운·은신 조건 전체를 대체하지 않는다.

`--lifecycle`은 현재 월드 액터·컴포넌트·UI컴포넌트·UAudioComponent 수를 추가 기록한다. PlaySound2D의 ActiveSound, Slate widget/input 구독 총수, 폐기된 월드의 참조, VRAM은 이 수치에 포함되지 않는다. 프레임 계측은Tick 간격 mean/p95/p99/max 및33.3/50ms 초과 횟수이며 GPU시간·입력 지연과 구분한다. CPU2논리/16.66% 제한 성능을 무제한 성능으로 인증하지 않는다.

기준·상태표·초기조건·경계 실제거리·실행순서·원본해시·전후 결과: `Saved/Automation/Review/Consistency20261203`. 임계값 없는 비치명 피격의 작업 취소 정책, 시각/판정 오차, 최대 순간 지연, 장시간 메모리 예산은 기준 미정이다. 기존 최적화 검수의1.5m 허용치는 내부 테스트값이며 사용자 승인 규격으로 해석하지 않는다.

# Escape Sea 도구 사용 구분

## 정비소·F8 국소 검수 · ST-032~037

`node Tools/QA/service_hub_review.cjs <label>`은 실제 F8 키·CEF 버튼 클릭과 정비소/안전 구역/드론 조건/속도/추적41항목을 확인한다. Shipping은 `--package --shipping`, 활성 배포 EXE는 `--release`도 붙인다. 단일 엔진만 실행하고 기존 CPU Job 제한을 유지한다. 결과는 ServiceHubReview/runtime.json과 해당 label-result.json. 제작 에셋은 이미 연결되어 있으므로 servicehubapply/materialfix 등을 검수 대신 재실행하지 않는다.

전체 안정화의 읽기 전용 에디터 참조 수집은 `python Tools/run_review.py systemlinks <label>`. 저장된 맵/컴포넌트와 Asset Registry 의존성을 수집하며 에셋을 저장하지 않는다. 수집 PASS를 시각 품질 통과로 해석하지 않는다. 결과는 `Stabilization/editor-links.json`.

게임 화면 직접 조작은 CPU/저장 격리가 있는 `run_review.py manual <label>`로 시작한다. 기존 `Presentation/qa_session.py`는 CPU Job 제한 없는 과거 보조이므로 새 검수 실행에 사용하지 않는다. `C:/Users/pkt10/venvs/cuda/Scripts/python.exe Tools/QA/review_game_window.py <shot> --execute [--key E] [--click X Y]`는 현재 manual 검수 PID의 실제 창만 캡처/조작한다. 입력은 명시적 execute와 해당 창 포커스가 있어야 하며, 다른 앱을 캡처하지 않는다. 결과/입력 증거는 `Stabilization/Window`에 저장한다. 도구 존재만으로 수동 완주를 통과 처리하지 않는다.

**최신 CPU 보호:** Windows Job Object 강제 제한과 실제 Unreal 재검사를 완료했다. 입력 6개·렌더 29개 통과, 최종 자식 포함 최고 CPU 약 17.01%, 사용자 저장 유지. 이 장치는 검수 과부하 방지이며 일반 게임 자체의 최적화를 대신하지 않는다. `PARTS.md` 최신 기록을 따른다.

실행 게임 코드는 `Source/mama`에 있다. 에셋 제작 스크립트와 과거 검수 기록을 현재 게임 코드에 다시 덮어쓰지 않는다.

| 역할 | 진입점 |
|---|---|
| C++ 빌드와 모듈 반영 | `python Tools/BuildMama.py` — ASCII 빌드 캐시 사용, 최대 작업자 2개 |
| 단일 회귀 검사 | `python Tools/run_review.py <mode>` — 사용자 저장과 분리, 180초 제한, CPU 범위 제한 후 실행, 실행한 자식 프로세스만 정리 |
| HTML UI 검사 | `node Tools/test_*.cjs`의 해당 기능 검사 |
| 레벨·에셋 제작 | `IntegratedCity/`, `Presentation/` — 명시한 대상만 실행. 전체 생성·전체 임포트 도구를 국소 수정에 사용하지 않음 |
| 제작 원본 | `Source/SourceArt/` — 런타임 소스 검색·컴파일 대상과 분리 |
| 과거 기록 | `_Archive/20261129_cleanup` — 기본 검색/AI 읽기/실행 제외, 명시적 확인·복원 요청 때만 접근 |

검사 mode: `movement`, `harbor`, `exploration`, `checkpoint`, `experience`, `drone`, `input`, `audit`, `lobby`, `balance`, `presentation`, `escape`, `visual`. `visual`만 실제 렌더러를 사용한다. NullRHI 검사 통과로 화면·청취·성능 검수 완료를 판단하지 않는다.

줍기 연결의 읽기 전용 진단은 `python Tools/run_review.py pickupinspect <label>`이다. 현재 서기·바닥 줍기·GitHub 수중 줍기의 스켈레톤, 프레임별 관절 위치와 무릎 굽힘 방향을 `Saved/Automation/Review/PickupConnections/current-clips.json`에 기록한다. 에셋을 저장하거나 변경하지 않는다. 검사 PASS는 데이터 수집·연결 확인 성공이며 모션 품질 통과를 뜻하지 않는다.

`pickupaxis`는 이전 바닥 클립의 6개 다리 회전 트랙을 수정했던 일회성 적용으로 재실행하지 않는다. 최신 사용자 지시에 따라 게임은 해당 클립 대신 GitHub 원본 `DV_Pickup`을 사용한다. 현재 검증은 `pickupreview`(실제 원본 재생·리그·바닥 침투)와 `pickupgpu`다. 전체 애니메이션 재임포트나 기존 복구 도구 재실행은 필요하지 않다.

최신 상태는 `PARTS.md`, 실제 검수 범위와 미완료 항목은 `FINAL_REVIEW_TODO.md`를 따른다. 검수 결과는 `Saved/Automation/Review`에 저장한다. 검사 때문에 사용자의 `Saved/SaveGames` 파일을 덮어쓰지 않는다.

## 최신 배포 반영

`python Tools/run_review.py fpfilm <label>`은 오리발과 용접기의 획득 거리와 손에 든 상태를 확인하고 1인칭 손동작을 촬영한다. `repairsense <label> --film`은 수리 3단계에서 정비소 안쪽의 쿼터뷰와 선체 프레임, 1인칭 복귀를 확인하고 촬영한다. 패키지에서는 `--package --shipping`을 붙이며 프레임과 `runtime.json`은 격리된 사용자 폴더에 저장된다. `Tools/QA/film_check.py`에 촬영 폴더를 넘기면 실제 시간 영상과 타일 시트가 생성된다.

`LIVE_PROJECT_RULES.md`에 따라 원본 코드 변경은 `BuildMama.py`로 에디터에 반영한 후 다음 절차로 활성 배포를 갱신한다.

1. `python Tools/QA/package_game_review.py --prepare` 성공 후 `python Tools/QA/package_game_review.py`로 Development·Shipping을 함께 패키징한다. 준비와 완료 시 소스 해시가 같아야 한다.
2. 변경된 동작에 맞는 JSON 검수로 Shipping을 확인한다. 원본 줍기는 `python Tools/run_review.py pickupreview <label> --package --shipping`, 수리·정비소 산소·실배치 인식은 `python Tools/run_review.py repairsense <label> --package --shipping`이다. Shipping 로그가 없어도 JSON이 새로 생성되고 검사에 통과해야 한다. 진단 포트를 사용한 성공만으로 일반 실행을 대체하지 않는다.
3. `python Tools/run_review.py balance <label> --package --logic-only` 등 변경된 로직을 Development 패키지의 NullRHI로 검증하고 `python Tools/run_review.py editorverify <label>`로 원본 에디터 맵·게임 모드·잠수부 연결을 확인한다. 실제 화면은 2번 Shipping 렌더 검수로 별도 확인한다.
4. `python Tools/run_review.py releasepublish <label>`로 기존 `EscapeSeaRelease/Build/Windows`, `ZipTest`, 배포 ZIP을 갱신한다. 기본 mama.exe는 Shipping 실행 진입점이다. 이전 배포는 `ReleaseBackups`에 보존하며 사용자 저장·설정을 유지한다. ZIP CRC와 실행 파일·Paks·UI 해시를 확인한 뒤 경로를 교체한다. 최신 `release.json`과 `Saved/Automation/Review/Package/published.json`이 완료 근거다.

배포 후 같은 검수 mode에 `--package --shipping --release`를 붙여 실제 교체한 실행 경로를 최종 확인한다. `--cef-debug`는 문제 진단에만 사용하며 진단 포트 없는 일반 실행 통과도 확인한다.

`repairsense`는 E키 3회로 잠수함 0~3단계 메시·조명을 기록하고, 정비소 안 산소 유지·밖 소모·빈 산소통 내부 안전, 실제 위치의 서식 몬스터가 16m에서 감지해 접근하는지를 검사한다. 결과와 단계별 화면은 실행 프로필의 `Saved/Automation/Review/RepairSenseReview`에 저장한다. 몬스터는 재배치하지 않으며 플레이어 위치/장비/부품만 격리된 검수 실행에서 준비한다. 화면 증거는 셰이더 준비와 구조물 가림도 함께 확인한다.

도구 실행은 기존 CPU 보호와 권한 절차를 유지한다. 문서만 변경하거나 사용자가 보류한 경우를 제외하고 EXE를 옛 버전으로 남겨둔 채 완료하지 않는다.

패키지 단일 검사는 `python Tools/run_review.py input <label> --package --held-input`처럼 실행한다. 지원 모드는 `input`, `presentation`, `checkpoint`, `escape`이며 기존 PackageBuild의 실행 파일을 사용한다. 실제 기본 렌더러·1280×720·60FPS 상한·CPU 보호·저장 격리를 유지한다. 입력 검사는 HTML 연결과 로딩 완료도 요구한다. 제한 환경의 CEF 실패는 게임 결함으로 확정하지 않는다. `--sync-pso`는 종료 PSO 대기를 구분하기 위한 진단 옵션이며 일반 게임 설정을 바꾸지 않는다. 이 진단은 아직 실행하지 않았다.

CPU 제한은 `review_cpu.py`가 Windows Job Object로 강제한다. 사용 가능한 논리 프로세서의 1/4 이하(최소 1개, 최대 2개)와 해당 CPU cycle hard cap을 설정한다. 프로세스는 일시 중단 상태로 생성해 작업 객체에 연결한 뒤 실행하고, Python 부모 범위는 변경하지 않는다. 작업 소유자가 종료되면 그 자식 작업만 정리된다. 설정 실패 시 엔진을 실행하지 않는다. `run_review.py`는 0.5초마다 실제 mask와 전체 작업 트리 CPU를 감시하고, 범위 이탈/명백한 초과 시 해당 작업을 즉시 중지한다. 스케줄러·집계 구간 때문에 짧은 CPU 샘플은 hard cap 수치와 약간 다를 수 있다.

경량 검사는 `python Tools/test_review_cpu.py`. 실제 재검사 근거는 `Saved/Automation/Review/cpu-job-final-*`, `cpu-job-render-final-*`이다. 전체 검사 실행은 경량 검사와 구분한다. 공식 API 근거: [Job affinity 제한](https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-jobobject_basic_limit_information), [CPU cycle hard cap](https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-jobobject_cpu_rate_control_information).

거리 필드 생성·Lumen 설정과 캐시 위치는 유지한다. 재임포트된 에셋은 캐시 생성이 필요할 수 있으며, 제한 상태에서는 준비 시간이 길어질 수 있다. 과거 제작·검수 스크립트의 직접 Unreal 실행은 이 제한 도구를 통과하지 않으므로 종합 검수에는 위 진입점을 사용한다.

## 최종 탈출·정비소·위협 반응 검수 · 2026-11-30

`python Tools/run_review.py repairsense <label> --finale`는 실제 정비소 측면/둘레/남쪽 이동 10구간, UI·승선·포획·조타·재시도·승리·리셋을 검수한다. 이동을 이미 확인한 뒤 컷신만 보정했을 때는 `--shots-only`를 추가한다. `--threat`는 손전등 노출/가림/소등·빈 배터리, 실제 QTE 속도 다양성/실패, 전역 소리 조사·연속 이동·순회 복귀를 확인한다. 두 검수는 `--package --shipping` 및 배포 후 `--release`를 지원하며 각 격리 실행의 fresh JSON을 필수 확인한다.

정비소의 원본 배치 변경은 `finalbayapply`로 한 번만 적용했다. `FinaleUpdate/bay-applied.json`이 재적용을 차단하므로 기존 수정 도구를 다시 실행하지 않는다. 최종 탈출의 일반 로직 회귀는 `escape`(19개), 수리/회복 연결은 기존 `repairsense`, 저장 호환은 `checkpoint`를 사용한다. 변경 구간 검수와 전체 수동 완주를 구분한다.


## ST-028 국소 최적화 검수

`python Tools/run_review.py repairsense <label> --optimization`은 실제 렌더·셰이더 준비 후 기존/최적화 효과300회와 크라켄 이동600단계의 함수 경과시간·호출 수를 비교한다. 보이는 아이템 위치, 화면 밖 효과 수명/반환, 캐시 만료·정지·소리/위치 변경도 확인한다. 패키지는 `--package --shipping` 추가. 게임 규칙은 기존 `--threat`, 실제 회수는 `pickupreview`로 별도 검수한다. CPU/저장 격리는 기존 도구를 따른다. 함수 시간은 전체 FPS나 GPU 성능 수치가 아니다.


## 잠수부·손전등·도로 보급 검수

`python Tools/run_review.py repairsense <label> --diver-comfort`는 실제 키 입력 경로로 대기/네 방향/대시/줍기 취소/가방 복귀를 검사하고, 동일 장면 손전등 전후 프레임과 자연60초 보급 재배치·E 회수·저장 호환을 확인한다. 결과 `DiverComfortReview/runtime.json`의42개 검사, 동작/조명 PNG. Shipping은 `--package --shipping`, 활성 교체본은 `--release` 추가. 저장 격리/CPU 제한 유지.
