# Escape Sea 도구 사용 구분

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
