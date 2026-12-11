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

## ST-042 · QTE 우선 개선·탐색 UI 최적화 · 20261204_221426_757759

연속 QTE의 위치/속도 차이를 보장하고, 녹색 성공 구간·속도 표시·판정 위치 최대30Hz 전송을 적용했다. 브라우저 미리보기의 고정45~62% 판정도 현재 랜덤 구간으로 수정했다. 한 시도 동안 속도는 일정하다. QTE 실패 소음·보상/저장 규칙과 승인 모델/배치는 유지했다.

방문 기록은 각 방마다88사이트를 재순회하던 처리를 한 번 집계로 바꿨다. 근처 건물은50m 밖에서 태그/이름/제곱근 계산을 생략한다. 현재 상태로 매번 계산하며 복원 뒤 잔류하는 캐시를 추가하지 않았다. 실제23방 전부 방문·200회 비교: 에디터 Journal14.182→3.077ms, Shipping24.946→4.735ms(약81% 감소). Shipping NearbyLandmarks1.445→1.196ms. CPU 함수 비교이며 전체 FPS·VRAM·RSS 안정성 인증이 아니다.

원본/Shipping 최적화19·QTE/위협18, 원본 실제 CEF 레이아웃·회수3회, Development 저장34, 활성 교체 Shipping 회수3회 통과. 관련 JS는1,024회 위치/속도 차이·성공/실패·30Hz DOM 유지 검사 통과. 에디터·개발/Shipping·활성 EXE/ZipTest/ZIP 반영,80파일해시·ZIP CRC·사용자 저장/설정 보존. CPU2논리/16.66% 보호 중지 없음. 상세 경로와 백업은 PROGRESS 최신 절.

EDITOR_SETUP_TODO.txt에 사용자 에디터 설정7항목과 제거 가능한 코드, 선행 속성 노출을 기록했다. 사용자 완료 통보 전에는 목록의 구조를 바꾸지 않는다. 기존 메모리 증가 원인·목표PC FHD 성능·전체 수동 완주·다른 PC는 미검증 유지.

## ST-041 · 상태 일관성·중단 복구 검증 · 20261203_012035_398512

종료 상태 정리/중복 종료/늦은 탈출 입력 결함을 재현해 최소 수정했다. 원본·Development·Shipping·활성 교체 EXE61검사, 저장34·탈출26·위협17·비교11·Shipping 정비소/F8 41·탈출20 및 활성 EXE 탈출20 통과. 실제FHD1920×1080 디버그 화면, 정상 UI 새 게임3회/맵 재시작2회,12회 저장 복원을 수행했다. 원본/에디터/PackageBuild/활성 EXE/ZipTest/ZIP 동기화,80파일해시·CRC·사용자 저장/설정 보존 확인. CPU2논리/16.66% 제한 유지, CPU 보호 중지 없음.

전체 검증 완료는 아니다. 최종 반복의 현재 월드1188액터/1666컴포넌트/UI1은 유지되나 RSS3382.3→3627.7MiB 증가 원인 미확정. FHD Tick33.3ms초과111회/50ms초과55회/최대5059.4ms(로딩·재시작 포함), 안정60~144FPS·GPU/입력 지연·장시간 누수 없음은 미인증. 비치명 피격 취소/시각 판정 오차/최대 지연/메모리 예산 기준 미정. 전체 수동 완주·청취·다른 PC·모든 이벤트 조합은 미검증으로 유지한다.

전체 보고서 `SYSTEM_CONSISTENCY_REVIEW_20261203.txt`, 근거 `Saved/Automation/Review/Consistency20261203/completion.json`·판정표·상태표·전후 runtime JSON·프레임 원본. 복구 Before 및 소스/빌드 해시 보존.

## 평가·AI 활용 기준 점검 · 2026-12-02 · 충족 확정 전

다운로드의 평가 안내·AI 활용 공지·최종 보고서 양식과 이스케이프 씨 주간 활동보고서10~14주차를 대조했다. 13주차 두 파일은 SHA-256이 동일해1부로 취급했다. 빈 `주간 활동보고서_2026.hwp`는 근거에서 제외했다. `202204191 김유빈 게임 중간 보고서.docx`는 빚 상환·농사 게임이므로 Escape Sea 최종 보고서에 혼합하지 않는다.

| 팀원 | 활동보고서에서 확인한 역할 | 최종 보고서에 연결할 근거 |
|---|---|---|
| 김유빈 | 게임 구조·시스템, 플레이어/아이템/적 상호작용, 시작/이어하기/저장, UI, 시점·애니메이션 통합, 디버깅·난이도, 발표 자료 | 10~14주차 보고서, Game/Player/UI/Save와 해당 검증 기록 |
| 김태희 | 캐릭터·몬스터·아이템·구조물·잠수함 모델, 리깅·애니메이션, 동작 오류 수정, UI 디자인 참여 계획 | 10~14주차 보고서, Kevin 모델 원본·리그/모션 작업 기록 |
| 주승준 | 지형·맵·건물·도로·내부, 배치·간격·통행·페이드, 플레이 점검과 발표 아이디어 | 10~14주차 보고서, 맵·배치 검증 기록; 에셋 스토어 항목별 출처 추가 필요 |

역할 수행의 문서 근거는 확인했다. 다만 참여율100%·모델링·기획·배치를 직접 작성한 코드 줄수로 환산할 수는 없다. GitHub 작성자 계정만으로 AI 미사용을 판단하지 않는다. Kevin README_UNREAL에는 Claude+Blender MCP 제작이, UI 커밋 a096bd3에는 Claude 공동 작성이 명시돼 있다.

**AI 코드80% 이하는 아직 인증할 수 없다.** 잠정 범위91파일에서 공백/주석 시작 줄을 제외한11184줄, AI 주석 범위3815줄, 미분류7369줄을 집계했다. 이는 표시 범위 점검이며 실제 AI 비율이 아니다. 미표시 코드 중에도 이 대화에서 AI가 만든 StartSubmarineDeparture와 FDepartureInput이 있으므로 미분류를 본인 작성으로 간주하지 않는다. 이 잠정 범위를 공식 집계에 쓴다면 AI·외부 코드가 아닌 작성분2237줄 이상의 근거가 필요하다. HTML/CSS·제작 도구·테스트·생성 코드 등을 포함하는 공식 집계 규칙과 실제 작성 경위를 확인해야 최종 비율을 낼 수 있다.

남은 항목: 알려진 AI 코드의 출처 시작/끝 주석 누락 보완, 전체 코드 출처 분류 및 실제80% 계산, 보고서 AI·외부 부분 노란색 표시, 에셋별 출처·상업적 이용 근거·AI 도구 정리, 팀원별 설명 가능한 구현/선택 이유/검증 사례, GitHub와 제출 빌드 버전 일치, 일반 플레이 전체 완주·다른 PC 실행.

GitHub main은11/29 커밋687785b, 현재 배포는12/2 버전20261202_225644_453605으로 다르다. 폰트2종의 SIL OFL 고지는 확인했다. 기타 모델·맵·이미지·사운드·영상·에셋 스토어 자료의 상업적 이용을 일괄 확정하지 않았다. Claude/OpenAI 공식 약관은 참고하되 실제 사용한 상품/플랜과 제3자 자료의 조건을 각각 확인한다.

주간 보고서의12·13·14주차 날짜/제출 주차에 복사된 이전 값이 남아 있다. 원본은 수정하지 않았고 최종 보고서에서 해당 날짜를 그대로 복사하지 않는다.

근거: `Saved/Automation/Review/AICriteria20261202/assessment.json`, `weekly-source.json`, `weekly-roles.csv`, `code-origin-ledger.csv`. 게임 코드·맵·배포본은 변경하지 않았으며 재빌드하지 않았다.

---

## ST-040 완료 · 최종 포획 연출·첫 F 입력 · 20261202_225644_453605

크라켄 본체가 접근하며 기울고, 원본 공격 애니메이션을 항상 갱신하도록 했다. 기존 감싸기 촉수는 원본 리그의 kr_tentL_1/kr_tentR_1에서 이어지며, 잠수함 상승 후 감싸도록 순서를 조정했다. 카메라를 넓히고 연결 피부를 어두운 유기체 재질로 맞췄다. 원본 메시·모션 교체, 맵 재배치는 하지 않았다.

출항 시 문/해치/레버/로커를 올바른 장착 소켓 위치에 닫고 정상 크기와 방향을 유지한다. FBX 소켓의100배 마커 스케일·좌표계 회전 및 같은 소켓 재연결 시 스냅 생략 문제를 분리했다. 원래 정박 transform과 소켓 이름은 메모리에 저장하여 리셋 때 복원한다. 사용자 저장/설정과 배치는 보존했다.

F는 브라우저 초점/화면 상태 갱신 전 Slate 키 입력에서 즉시 받으며 네이티브 경로도 보완했다. 입력 전처리기는 종료 시 해제한다. 실제 Slate F 이벤트, 탑승 즉시 F(화면 상태 전달 전), 포획/해제/재시도, 부품 정렬·원복 검증을 포함했다.

에디터 모듈·저장맵 검증, 탈출 로직26·실제 렌더20, Development 저장34, Shipping20·활성 교체 EXE20을 통과했다. 원본/Development/Shipping/활성 EXE/ZipTest/ZIP을 동기화하고 파일 해시·ZIP CRC·사용자 저장 보존을 확인했다. 전체 수동 완주·장시간 안정성은 별도 검수로 유지한다. 근거: Saved/Automation/Review/FinalePolish20261202/completion.json 및 Package/published.json.

## ST-039 완료 · 잠수함 탑승·출항 · 20261202_220846_876752

원본 Blender 선체·내부 모델은 정상이었다. Unreal에서 내부 부품이 선체 옆으로300cm 어긋나 있어 기존 내부/문/레버3액터를 선체 원점·회전·크기에 맞췄다. 나머지953액터의 사용자 배치·태그를 보존했으며 메시 교체나 다운로드는 하지 않았다.

최종 수리 후 별도 탈출구로 이동하는 대신 선체 가까이에서 E로 탑승한다. 1인칭 운전석에서 정지 대기하다 F로 출항한다. A/D 조타와 크라켄 포획·비상 조타·재시도·탈출 연출을 유지한다. 출항 경로는 연출용 고정 경로이며 자유 항해 기능은 추가하지 않았다.

에디터 빌드·저장맵, 탈출 로직21, UI26 및 runtime/ending UI, 실제 렌더 탈출17, Development 저장34, Shipping 탈출17 및 활성 교체 EXE 탈출17검사를 통과했다. Development/Shipping·활성 EXE·ZipTest·ZIP 동기화 및 해시·CRC·사용자 저장/설정 보존을 확인했다. 전체 수동 완주·장시간 안정성 검수는 별도 항목으로 남긴다. 근거: Saved/Automation/Review/Cockpit20261202/completion.json 및 Package/published.json.

## ST-038 완료 · 20261202_173209_793169

사용자가 바꾼 배치를 보존하고 저장·드론 마커2개와 가로등5개 조명을 위치/회전에 맞춰 연결했다. 원본41·저장34·Shipping41·실제 교체 EXE41 통과. 저장맵에서949개 다른 액터 transform/태그 보존, EXE·ZipTest·ZIP 동기화 확인. 근거: PROGRESS.md 및 UserLayout20261202/completion.json.

---

## ST-032~037 완료 · 20261202_164605_730539

ST-032~037 완료. 20261202_164605_730539에 큰 발광 저장 표지·넓힌 정비소와 안전 구역·크라켄 시각 추적 해제·전력 수리 후 드론·속도20%·F8 체험 메뉴를 반영했다. 원본 에디터/Development/Shipping/활성 EXE·ZipTest·ZIP 동기화, 실제 교체 EXE41검사와 사용자 저장/설정·52파일 해시·ZIP CRC 확인. 최종 배포본 정비소41·위협17·탈출21 및 저장34 통과. 원본40·위협17, 앞선 드론62·수리28도 유지. 전체 수동 완주/장시간/모든 화면 비율 검수와 구분. PROGRESS.md와 ServiceHub20261202/completion.json 참고.

---

## ST-029~031 실제 동작 검수 · 20261202_000654_000719

기존 코드가 지면 부근의 정지 상태를 StandIdle로 강제하는 것을 확인했다. 원본 수영 클립 자체에는 발차기가 있고 이전 재현 촬영에서도 재생되고 있었다. 원본 클립을 교체하지 않고 대기 상태 선택·수영 템포·줍기 후 이동 전환과 조명 시인성을 수정했다. 실제 입력 검수는 DemoMove를0으로 두고 PlayerInput의 W/D/S/A/Shift 키 상태를 사용했다. 입력 해제와 누름을 같은 프레임에 넣으면 상쇄되는 검수 문제를 고친 후 다시 검사했다.

| Shipping 단계 | 클립 | 이동 거리(2.2초) | 발 관절 위치 변화(메시 공간) |
|---|---|---:|---:|
| 0 | SwimIdle | 0.0cm | 13.7cm |
| 1 | Swim | 835.8cm | 65.2cm |
| 2 | Swim | 834.5cm | 65.8cm |
| 3 | Swim | 833.8cm | 65.4cm |
| 4 | Swim | 833.3cm | 55.5cm |
| 5 | SwimFast | 1345.5cm | 22.8cm |
| 6 | Swim | 836.0cm | 65.3cm |
| 7 | Swim | 0.0cm | 0.0cm |
| 8 | Swim | 775.7cm | 49.9cm |

단계0 물속 대기,1 전진,2 오른쪽,3 후진,4 왼쪽,5 대시,6 줍기 중 이동 전환,7 가방 일시정지,8 가방 복귀 후 전진. 발 위치 변화는 이동/회전으로 생긴 월드 좌표 차이가 아니라 메시 공간의 포즈 변화다. 별도 최종 모션 촬영의 무릎 각도도 `joint-analysis.json`에 기록했다. 캡처: `shipping-motion-01-0.png`, `shipping-motion-01-1.png`, `shipping-motion-02-0.png`, `shipping-motion-02-1.png`; 전체 포즈/관절 샘플은 `final-motion.json`이다.

손전등 전후는 같은 카메라·잠수부 포즈에서 기존18000/32m/48도와 새60000/60m/65도를 비교했다. `shipping-flashlight-before.png`와 `shipping-flashlight-after.png`를 확인했다. 광원 감쇠 거리60m는 설정값이며 안개·가림·표면 재질에 따라 실제 보이는 밝기는 달라진다.

도로 후보는 현재 Harbor_Mk2 아스팔트 영역에서 생성하고 플레이어 경계·실내·경사·장애물·기존 상호작용 지점을 검사했다. 지형 조회는 초기화 때만 수행하고 1분 갱신에는 기존 오브젝트/위치 목록을 재사용한다. 실제 E 입력으로 산소/배터리를 회수했고, 자연 경과 60.009초에 재배치·재수거 가능 상태·사이트 수 불변을 확인했다. 저장 시드·위치·남은 시간 복원, 잘못된 수명61초 거부와 상태 보존, 추가 도로 슬롯이 없는 구버전 저장도 확인했다.

## ST-029~031 잠수부·손전등·도로 보급 완료 · 2026-12-02

최신 활성 배포 **20261202_000654_000719**. 바닥 가까이 멈춰도 서기 대신 승인 원본 SwimIdle을 사용한다. 일반 수영1.35배·대시1.15배 재생, 줍기 성공 후 이동하면 수영으로 즉시 전환한다. 손전등 강도18000→60000·감쇠거리32→60m·내부각25→38도·외부각48→65도. 어두운 설정의 잠수복 보조광35→75·반경360→520cm로 다리 시인성을 보강했다.

기존 고정 보급품에 도로 산소보충8개·배터리8개를 추가해 각각8→16개로 늘렸다(기존 예비 산소통은 유지). 기존 사이트 끝에 추가해 저장 ID를 보존했다. 현재 맵 도로의 평평하고 막히지 않은318개 후보 중 무작위로 배치하며 60초 주기로 같은16개 오브젝트를 재배치한다. 수거한 것도 다음 주기에 다시 나오고 위치·남은 수명은 저장/복원한다. 기존 고정 보급품에는 새 소멸 규칙을 적용하지 않았다.

원본 실제 WASD·회수·자연60초·저장 검수42개, 최종 조명 모션 촬영·에디터 연결, Development 저장34개, Shipping 동작42개·위협17개·승인 원본 회수3회·최종 탈출11개, 실제 교체 EXE 동작42개 통과. 전체 수동 완주·장시간 누수·모든 화면 비율 검수와 구분한다. 원본 에디터·Development/Shipping·활성 Build/Windows·ZipTest·ZIP 동기화 및 핵심51파일 해시·ZIP CRC·사용자 저장/설정 보존 확인. CPU 제한 유지, 보호 중지 없음.

근거: `Saved/Automation/Review/DiverComfort20261201/summary.json`, `editor-runtime.json`, `shipping-runtime.json`, `release-runtime.json`, `joint-analysis.json`, `diver120*-result.json`, `Package/published.json`. 맵·UI·설정·승인 모델/리그/애니메이션 에셋은 바꾸지 않았다.

---

## ST-028 측정과 적용 판단 · 20261201_200148_231709

사용자 제공 Arena06 v1.7.1 PDF 23쪽을 검토했다. p4~6의 동일 조건·프레임/스레드 구분, p7~11의 풀링·표현/판단/규칙 분리, p12~19의 인스턴싱/컬링 비교 원칙을 Unreal에 대응했다. 엔진 공식 참고: [성능 프로파일링](https://dev.epicgames.com/documentation/en-us/unreal-engine/introduction-to-performance-profiling-and-configuration-in-unreal-engine?application_version=5.7), [Stat 명령](https://dev.epicgames.com/documentation/en-us/unreal-engine/stat-commands-in-unreal-engine?application_version=5.7). API 동작은 설치 UE5.7 소스의 AActor::WasRecentlyRendered로 확인했다.

- 표현: 최근 렌더 이력을 기준으로 회수 아이템의 2.5cm 부유 transform만 생략한다. 상태/상호작용/보상은 계속 처리하며 화면 복귀 때 현재 게임 시각으로 움직임을 계산한다.
- 판단 빈도: 크라켄의 세 수직 roof sweep만 짧게 캐시하고 결과 배열을 세 조회에 재사용한다. 실제 이동 sweep과 공격/소리 조사/순회는 매 프레임 처리한다. TTL 0.1초·수평 이동1m·방향 변화·새 소리로 무효화한다.
- 기존32개 효과 풀은 유지했다. 화면 밖 효과도 나이를 갱신하고 종료·숨김 처리하는지 검수했다. 메시 병합/인스턴싱·렌더 설정 변경은 이번 실측 대상 밖이며 강제로 적용하지 않았다.

| Shipping 비교 대상 | 매 프레임 방식 | 최적화 방식 |
|---|---:|---:|
| 아이템 transform / 효과 함수300회 | 10,800 | 600 |
| 효과 함수 경과시간 합계 | 15.086ms | 2.963ms |
| 수직 지형 sweep / 이동600단계 | 1,800 | 300 |
| 크라켄 이동 함수 경과시간 합계 | 9.784ms | 3.319ms |

동일 로드 장면·고정60Hz 단계로 기존 갱신 방식과 새 방식을 비교했다. 효과는 두 방식을 교대로 호출하며 게임 시각을 동일하게 진행했고, 이동은 같은 출발 위치/소리 목표로 각각600단계를 수행했다. 실제 게임 장면을 렌더하고 셰이더 준비 후 측정했다. 1280×720/60FPS 상한·2논리CPU/머신16.66% 제한 아래 단일 검수 실행의 함수 경과시간 합계다. 스케줄링·렌더 대기 등에 영향을 받을 수 있어 전체 프레임/GPU 성능 개선율로 환산하지 않는다. 이동 경로 최대 차이 66.67cm는 이 검수 경로의 수치이며 모든 맵 경로의 상한은 아니다.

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

# 최종 탈출·정비소·UI·빛/소리 반응 검증 · 2026-11-30

최신 활성 배포는 **20261130_223704_694771**다. 원본 에디터·Development/Shipping·활성 Build/Windows·ZipTest·ZIP·PackageBuild가 같은 최종 소스/에셋/UI를 사용한다. 사용자 저장·설정 보존과 ZIP CRC·핵심 43파일 해시를 확인하고 실제 교체한 Shipping의 탈출 연결까지 검사했다.

- ST-022: 실시간 출항·포획·조타·해제/상승 컷신의 카메라·전용 조명·높이·촉수/셔터 동작·선체 방향·해치 동반 이동 개선. 순회 크라켄과 컷신 크라켄 중복 표시 방지/리셋 복원. 탈출 로직 19개 및 실제 렌더 연결 통과.
- ST-023: 잠수함 중앙 정렬, 남쪽 셔터 5m 개방, 탱크랙 후면 이동. 원본 저장/재로드와 측면·둘레·남쪽 10개 구간 실제 이동 통과. 수리/회복 28개·저장 34개 유지.
- ST-024: GitHub ui-deep-sea-horror `79acbcc278b6946f3732d1763c464f97f0e07805` 통합. 원본 UI 충돌 없음, LFS 이미지 10개 해시/글꼴/참조 파일·UI 스크립트·실제 화면 확인.
- ST-025: 가시선이 열린 플레이어 손전등에 최대 48m 관심, 소등·빈 배터리·숨기·안전 구역 유지. 크라켄은 회수 실패 소리를 거리 제한 없이 조사하고 연속 이동 후 순회 복귀.
- ST-026: 회수 QTE 시도별 0.75~1.55배 무작위 속도, 한 시도 중 고정. 실제 속도 다양성·실패 소리/재시도 및 Shipping 원본 회수 3회 통과.

전체 수동 완주·실제 청취·모든 모달/화면 비율·장시간 누수 검수는 기존 잔여 항목으로 유지한다. 이번 검수는 변경 구간 중심이며 전체 수동 완주로 표시하지 않는다.


패키징 122.87초/Development+Shipping/종료 0/원본 107파일 해시 불변. Shipping 실제 이동·탈출 연결 21개, 빛/소리/QTE 17개, 회수 3회, Development 저장 34개, 원본 수리/회복 28개 및 탈출 19개 통과. 에디터 맵/게임 모드/잠수부 연결 확인. CPU Job 강제 제한 2개 논리 CPU·16.66%, 최종 검사 CPU 보호 중지 없음. 제한된 검수 수치를 일반 무제한 성능으로 해석하지 않는다.

근거: `Saved/Automation/Review/FinaleUpdate/completed.json`, `Package/plan.json`, `Package/result.json`, `Package/published.json`, 각 `finale-*-result.json`, `MamaCityBlender/PackageReview/finale-package-final/.../FinaleReview/runtime.json`, `finale-threat-package-final/.../ThreatReview/runtime.json`, 실제 교체 EXE의 `finale-release-final` 결과. UI 초기 LFS 포인터와 한국어 입력 인코딩 문제는 배포 전 수정·검증했다. 복구 사본은 `C:/Users/pkt10/SeaStabilizationCheckpoints/Finale20261130`.

---

# 현재 수정·검수 보고 · 2026-11-29

최신 배포 **20261129_204034_059515**에 후속 ST-020~021/빈 저장 재시작 안내까지 반영 완료했다. 패키징138.85초, 저장34개, Shipping 수리·회복·감지, 에디터, 활성 핵심27파일/ZIP CRC/사용자 저장, 실제 교체 Shipping 실행을 통과했다. 아래 원본만 반영/배포 대기 및 성능 표는 이전 작업 시점의 이력이다. GitHub에는 모델·리깅·애니메이션 원본과 임포트 에셋·코드·설정 전체를 포함하고 생성 캐시·임시 자료는 제외한다.

후속 ST-020~021은 원본/에디터에만 추가했다: 시작/사망 저장 시점 선택(최근10개+최신 슬롯) 및 잠수함/부속18개 내부350cm 이동. 에디터 빌드·관련 NullRHI 검사34개·메뉴 스크립트·맵 저장/재로드 통과. 사용자 요청의 간단 확인 범위로 실제 UI 투어와 재패키징을 생략했으므로 아래 배포/성능 수치는 후속 변경 전 버전이다.

최신 활성 배포는 **20261129_201016_067919**다. 요청한 카메라·정비소 이동·조명 선택·손전등 강화·자원 회복·고립 방파제 정리를 원본 에디터와 활성 EXE/ZIP에 반영했다. 구현된 기능 전체는 FEATURES.md다.

## 변경 내용

- 카메라: 24cm SpringArm 충돌 검사. 벽 앞에서 약147cm까지 근접하고, 시야가 열리면1800cm 거리로 복귀한다. V 수직 시점 유지. 3m 이내에서는 로컬 플레이어 몸/손전등 모델을 숨겨 등이 화면을 채우지 않게 하며 빛은 유지한다. 투명 실내 벽·숨긴 지붕은 카메라 충돌에서 제외한다.
- 배치: 정비소·잠수함·시작/수리/출입/장식52개를 서쪽18m, 간섭 컨테이너3개를 별도 이동. 도로 여유·주변 소품·태그·저장/재로드 확인. 초반 오리발·용접기는 시작 지점 상대 배치, SAVE는 선체 기준 기존 탐색으로 따라간다. 고립 테트라포드5개만 제거하고 묶음 방파제/원본 에셋은 보존했다.
- 조명: 어두운 심해가 기본. 기존 환경광 경로의30%와 카메라 노출 −1stop을 적용하고, ESC → 설정 → 관리자 설정에서 기존 밝기로 돌아갈 수 있다. 선택은 기존 설정 저장 경로로 유지한다. 손전등 강도6000→18000, 반경23→32m, 외측 반각33→48도.
- 정비소: 초당 산소+8/체력+4/배터리+6초, 최대치 제한. 일시정지·종료·탈출 단계에서는 기존 진행 정지 조건을 따르고 밖에서는 기존 산소/배터리 소모로 돌아간다.
- 실제 UI에서 새 select 팝업 클릭 시 WebBrowser/Slate SharedPointer 오류로 종료3을 발견했다. 네이티브 팝업 없는 라디오 두 개로 변경 후 직접 두 밝기 선택·새 게임·V·ESC·메뉴 종료를 확인했고 종료0이었다.

## 검증·반영

원본 카메라/조명/회복 렌더 검수, E 수리3회/4가지 외형·산소 경계·몬스터 감지/귀환28개, 원본/패키지 checkpoint28, 설정 기본값·저장·전달 검사 통과. 새 Shipping에서 초반 장비/카메라/조명/회복과 수리 회귀 모두 실패0. 승인된 잠수부 리깅·원본 모션·스켈레톤은 변경하지 않았다.

Development+Shipping 패키징213.44초/성공/원본 불변. Build/Windows·ZipTest·ZIP·PackageBuild/Package/Windows의 활성 반영과 핵심27파일·ZIP CRC를 확인했다. 실제 교체 경로 Shipping도 comfort-release-20261129 실패0/정상 종료. 원본97파일 해시 재확인, 사용자 저장 보존. 실행 라벨과 조건은 TEST_RESULTS.md, 배치/복구/완료 명세는 Saved/Automation/Review/ComfortUpdate다.

## CPU·메모리

1280×720/기본 렌더러/Shipping의 짧은 격리 검수다. Job으로12개 논리 CPU 중2개, 전체16.66%를 제한했다. CPU는 전체 PC 기준의 게임 메인 프로세스 비율이고 RAM은 메인 프로세스 작업 집합이다.

| 실행 | CPU 평균 / 최고 | 플레이 RAM 평균 / 최고 | RAM 표본 |
|---|---|---|---|
| 새 패키지 수리·감지 검수 | 12.02% / 15.96% | 1,501.96 / 1,566.03MiB | 5초 구간6개 |
| 실제 교체한 배포 EXE의 신규 기능 검수 | 12.40% / 16.40% | 1,335.32 / 1,335.32MiB | 5초 구간1개 |

자식 프로세스 포함 수리 검수 CPU 최고16.28%. CPU 보호 중지 없음. 짧은 RAM 표본과 제한된 CPU를 무제한 일반 플레이 성능·메모리 누수 없음의 근거로 삼지 않는다. 이번 GPU/VRAM 별도 계측은 없다.

전체 수동 완주·실제 소리 청취·모든 해상도/모달·장시간 메모리는 미완료다. 직접 drag 시도는 긴 벽 회전 투어 완료로 표시하지 않았으며, Orbit/충돌·복귀는 실제 렌더 fixture로 확인했다. 기존 자동 완주363.36초와 단계별 수동 성공 기록은 TEST_RESULTS.md에 유지한다.
## ST-065 · 정비소 및 1인칭 동작 · 20261211_030443_436932

원본 맵에서 기능 없는 배치 소품 86개를 제거하고, 들어갈 수 있는 건물의 런타임 장식 가구 생성을 없앴다. 정비소 문, 저장 단말기, 드론 접근, 안전 구역 및 보급 입력을 Development에서 확인했다. 기존 스켈레톤에서 손목 굽힘을 제한하고 줍기의 뻗기·접촉·회수와 금고 회전을 다듬었다. 에디터와 Shipping 실제 장비 획득 및 6구간 자세 검수에 통과했다. 활성 배포 영상은 `Saved/Automation/Review/FilmCheck/FirstPersonFilm.mp4`다. 현재 장갑은 각 손에 단일 손 뼈를 사용한다.

## ST-066 · 상호작용·손가락·수리 카메라 · 20261211_034714_376188

160cm 상호작용과 195cm 회수·수리 유지 거리를 적용했다. 별도 1인칭 메시의 손가락을 30개 관절로 리깅하고 작업별 파지 포즈를 만들었다. 수리 세 단계 모두 정비소 내부 카메라에서 선체가 프레임에 들어오고, 종료하면 1인칭으로 돌아온다. 수리 간접 조명으로 어두운 선체를 확인할 수 있다. 활성 Shipping의 실제 장비 획득과 수리를 검증하고 EXE·Paks·ZIP을 확인했다.

