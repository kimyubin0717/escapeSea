# mama · 현재 작업 안내

## 다운로드 및 개발 환경

게임만 플레이하려면 **[최신 Windows 실행용 ZIP 다운로드](https://github.com/kimyubin0717/escapeSea/releases/latest/download/EscapeSea-Windows-20261203.zip)** 를 선택하세요. 언리얼 엔진과 프로젝트 원본은 필요 없습니다.

1. `EscapeSea-Windows-20261203.zip`(약 1.35GB)을 다운로드합니다.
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
