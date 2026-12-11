## ST-050~051 · 2026-12-09 · 한국어 패치·출항 경로 · 20261209_013251_962542

에디터 consistency 61·editorverify·repairsense 28·visual 30·finale film 25 PASS, UI JS 8종 PASS, ko() 22문구 영어 잔존 0, LABEL_UNTRANSLATED 0. departprobe 651지점 충돌 0(수정 전 지붕 겹침 재현). Development 61, Shipping finale 25·수리 18, 활성 EXE finale 25 PASS. 88파일·저장 보존 PASS. 3경로 실제 바이너리 동일(56D467AD30B4). 3D 라벨 화면 확인과 콘티 컨펌은 미완료.
## ST-047b~049 · 2026-12-08 · 출항·수리 외형·톤 · 20261208_234225_921610

에디터 repairsense 28·finale film 25·consistency 61·editorverify PASS. Blender QA 손상 선체: 뒤집힌 면/중복 정점/UV 면적0 모두 0. 텍스처 재임포트 후 설정 변경 0건. Development 61, Shipping finale 25·수리 18, 배포 후 활성 EXE finale 25 PASS. 88파일 해시·저장 보존 PASS. 활성 3경로 Shipping EXE 해시 동일. 첫 releasepublish는 Development 검증 기록 누락으로 실패했고, 검증 후 재실행 PASS. 수동 플레이 체감은 미실시.
## ST-046~047 · 2026-12-08 · 영상 연결·새 오프닝 · 20261208_222015_155266

원본/Shipping/활성 후반25항목씩, 탈출 로직26·Development 저장34·에디터 연결 PASS. FFmpeg 성공 영상48프레임 디코딩·첫/끝 검은 프레임·VP9/1280×720/24fps/2초 PASS. 실제 CEF 오프닝46초 자연 종료·SPACE 건너뛰기·각new1회·게임 시간 정지 PASS. 관련 JS 검사 PASS.

88파일 해시·ZIP CRC·저장/설정 보존·source_unchanged PASS. CPU보호 중지 없음. 전후 검수 영상은 약8Hz 샘플이며 전체 FPS 인증이 아니다. 상세 근거/제한: PROGRESS 최신 ST-046~047 및 C:/Users/pkt10/EscapeSeaFinale20261208/completion.json.

## ST-045 · 2026-12-08 · 1인칭 시점 · 20261208_211047_388172

에디터/Development/Shipping 빌드 PASS. 원본·Shipping·활성 EXE 각각1인칭33항목, Development 저장34, Shipping 출항/조타20, editorverify PASS. experience/runtime/drone JS PASS(QTE1,024회·드론33). 86파일해시·ZIP CRC·저장/설정 보존, 기존 로컬 수정55파일 크기/시각 보존 PASS. CPU보호 중지 없음.

최초 렌더 검사의 손전등 방향 실패는 절대 회전 보완 후 재검사 PASS. 첫180초 시간초과 및 렌더 정체 기록을 보존하며 장시간 성능 해결로 처리하지 않는다. 정확한 근거와 검수 범위는 PROGRESS ST-045 및 C:/Users/pkt10/EscapeSeaUpdate20261208/completion.json. 전체 수동 완주는 미실시.

## ST-043 · 2026-12-05 · 새 UI 국소 검사 · 20261205_212214_018998

JS 드론/조타33·QTE1,024시도·메뉴/저장/일시정지/엔딩 PASS. 720p/FHD 브라우저6화면씩12화면 PASS. 원본/Shipping/활성 EXE 탈출20항목씩, Development 저장34·최종 입력8(CEF/로딩 완료), 읽기 전용 editorverify PASS. 86파일해시·ZIP CRC·UI9파일의 모든 활성 경로 대조·개인 저장/설정 보존 PASS. CPU보호 중지 없음.

첫 입력 검사의 마우스 회전 실패 및 비정상 종료는 기록을 보존했다. 이전UI 비교8·새UI 재검사8은 PASS, 초기 로딩 시점 영향 가능성이 있으나 원인은 미확정. 상세 제한과 정확한 근거는 REVIEW_REPORT.md의 ST-043 및 C:/Users/pkt10/EscapeSeaUI20261205/completion.json. 전체 완주/장시간 안정성 인증은 아니다.

## ST-042 · 2026-12-04 · QTE·탐색 UI 국소 검사

에디터 빌드 PASS; test_runtime.cjs(1,024 랜덤 시도·판정·30Hz DOM 유지) 및 test_experience_ui.cjs PASS. 원본 최적화19/19·QTE/위협18/18·실제 CEF QTE 잘림/회수3회 PASS. Development 저장34/34, Shipping 최적화19/19·QTE/위협18/18, 활성 교체 Shipping 회수3회 PASS. 읽기 전용 editorverify PASS. 모든 엔진 검수 CPU2논리/16.66% 제한·개인 저장 격리, CPU 보호 중지 없음.

활성 배포20261204_221426_757759:80파일해시·ZIP CRC·사용자 저장/설정 보존 PASS. 실제23방/88사이트·200회 Journal: Shipping24.946→4.735ms. NearbyLandmarks1.445→1.196ms. 함수 비교이며 전체 FPS/장시간 메모리 검수는 아니다. 증거는 PROGRESS 최신 절의 정확한 경로.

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

## ST-038 완료 · 20261202_173209_793169

원본41, 저장맵7개 연결/949개 transform·전체태그 보존, Development 저장34, Shipping41, 실제 활성 EXE41검사 모두 통과. 사용자 저장/설정·52파일 해시·ZIP CRC 확인. 전체 수동 완주를 뜻하지 않는다. 근거: PROGRESS.md 및 UserLayout20261202/completion.json.

---

## ST-032~037 완료 · 20261202_164605_730539

ST-032~037 완료 · 20261202_164605_730539. 원본 ServiceHub40·위협17, 이전 드론62·수리28, Development 저장34, Shipping ServiceHub41·위협17·최종 탈출21, 실제 교체 EXE41검사 모두 통과했다. 실제 F8 키·CEF 클릭·시간 정지, 캡슐 통로·저장·드론 조건·몬스터/상자 스폰 안전 구역·추적 해제·속도 검증. 핵심52파일/ZIP CRC/저장·설정 보존 확인. 서버 재시작 중단은 증분 빌드로 복구, CPU 보호 중지 없음. 전체 수동 완주·장시간 안정성·모든 화면 비율 검수는 미실시. 근거: Saved/Automation/Review/ServiceHub20261202/completion.json.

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

# 안정화 검증 결과 · 2026-11-29

## 최종 배포 · 20261129_204034_059515

Development+Shipping 패키징138.85초/종료0/원본97파일 해시 불변. `savepoints-package-final-20261129` 저장34개 통과, `savepoints-shipping-final-20261129` 실제 E 수리·자원 회복·감지 실패0, `savepoints-editor-final-20261129` 원본 연결 통과. `savepoints-publish-final-20261129` 활성 Build/Windows·ZipTest·ZIP·PackageBuild의 핵심27파일/ZIP CRC/사용자 저장 보존 확인. 실제 교체한 Shipping의 `savepoints-release-final-20261129`도 실패0/정상 종료/CPU 보호 중지 없음. 아래 ‘간단 추가만/배포 대기’는 이전 검사 시점의 이력이다.

현재 기획 GAME_DESIGN.md와 원본 프로젝트 기준이다. 실제 실행 결과와 코드 읽기/자동 fixture/수동 전체 완주를 구분한다.

## 후속 간단 추가 ST-020~021 · 원본/에디터만

- `savepoints-submarine-inset-20261129`: 잠수함/부착 부품/수리·승선 표식18개를 북쪽350cm 이동. 내부100cm 여유 검사, 입구 여유350cm 증가, 태그·저장/재로드 통과. 맵 복구/재적용 방지는 `SavePointSelection/submarine-inset.json`.
- `mama-savepoints-build-final-20261129.log`: 에디터 모듈 성공 설치.
- `savepoints-checkpoint-20261129`: 초기 사망 선택 복원 검사 실패. UE 파일 시각이 초 단위로 동률이 되어 새 기록 유지 순서가 섞였음. 저장 데이터의 밀리초 시각 기준으로 정렬 수정.
- `savepoints-checkpoint-final-20261129`: NullRHI 관련 검사34개 통과. 최근10개/연속 저장 순서, 사망 후 선택한 상태와 시간 복원, 시작 메뉴 선택 복원, 경로 조작·없는 ID 거부, 기존 수동/자동 저장·이동한 선체 SAVE 확인. 사용자 저장 불변, CPU 보호 중지 없음.
- `test_savepoint_menu.js`: 사망 선택 화면 생성·기존 슬롯·중복 제거·선택 ID 전달 확인. 기존 `test_lighting_settings.js`와 수정 JS 문법 검사 통과.

이번 범위는 ‘기능 추가와 간단 체크’다. 실제 프로세스 재접속/사망 화면 클릭·렌더 투어·재패키징·EXE/ZIP 교체는 실행하지 않았다. 활성 배포20261129_201016_067919는 이 후속 변경을 아직 포함하지 않는다.

## 추가 요청 ST-016~019 · 20261129_201016_067919 반영 완료

최종 `comfort-shipping-20261129`에서 초반 두 장비의 정비소 상대 위치를 포함한 신규 기능 검사 실패0, `comfort-repair-shipping-20261129`의 실제 E3회/4상태·회복·감지 실패0, `comfort-checkpoint-package-20261129`의 Development 저장28개 통과. `comfort-editor-20261129` 원본 연결 통과 후 `comfort-publish-20261129`로 핵심27파일/ZIP CRC/사용자 저장을 확인했다. 실제 교체된 EXE의 `comfort-release-20261129`도 실패0/종료0. 패키징213.44초/원본 불변 및 최종 원본97파일 해시 확인. 아래 원본/중간 단계 결과와 구분한다.

- `comfort-layout-final-20261129`: 원본 맵 55개 이동(정비소/부속52+컨테이너3), 고립 테트라포드5 제거. 도로50cm 여유·주변 소품 간섭·저장/재로드 좌표·태그 확인. `ComfortUpdate/layout-applied.json`.
- `comfort-near-view-20261129`: 실제 렌더15개 통과. 벽 앞 카메라147.39cm, 시야선 개방·원래 거리 복귀·수직 시점·두 조명·자원 회복/상한/정지/외부 소모. 근접 시 몸체 숨김 화면 확인. 최종 오리발/용접기 연결 검사는 후속 Shipping에서 확인한다.
- `comfort-repair-regression-20261129`: 실제 E3회/수리4상태·정비소 회복·외부 산소 소모·빈 산소통 안전·실제 몬스터 감지/접근/귀환·모션 정지28개 통과.
- `comfort-checkpoint-20261129`: 이동한 정비소 SAVE와 저장/복원28개, NullRHI 조건.
- `node Tools/QA/test_lighting_settings.js`: 기존 설정 호환·어두운 기본값·두 라디오·전달·저장·재실행 복원 확인.
- `comfort-menu-manual-20261129`는 **실패** 기록: 새 select 팝업 클릭 시 SharedPointer IsValid / WebBrowser·Slate 스택으로 종료3. HTML 라디오로 변경한 `comfort-menu-radio-20261129`에서 실제 두 선택 클릭·새 게임·V·ESC·메뉴 종료 확인, 종료0/사용자 저장 불변. 기록 `ComfortUpdate/manual-ui.json`.

직접 마우스 drag도 시도했으나 자동화의 포커스/큰 입력 문제로 긴 벽 회전 투어를 완료했다고 표시하지 않는다. 같은 Orbit 함수와 카메라 충돌·복귀는 실제 렌더 fixture로 검증했다. 전체 수동 완주·실제 청취·장시간 메모리는 기존 미완료 상태다.

## 이번 미니맵 배포 검수

| 실행 라벨 | 결과·조건 |
|---|---|
| stabilization-minimap-render-20261129 | 원본 실제 렌더28개, 미니맵 표시/다른 HUD와 비겹침 확인 |
| stabilization-final-minimap-shipping-20261129 | 새 Shipping 기본 렌더러, JSON 실패0, E3회·4상태·산소 경계·실배치16m 감지, 지도 실제 화면 확인 |
| stabilization-final-original-pickup-shipping-20261129 | 새 Shipping GitHub 원본 줍기3회, 실패0/바닥 침투 없음 |
| stabilization-final-minimap-checkpoint-20261129 | Development NullRHI 저장/과거 시계 복원28개 통과. 실제 화면 검사와 구분 |
| stabilization-final-minimap-editor-20261129 | 원본 맵·게임 모드·잠수부·승인 모션 연결 읽기 전용 확인 |
| stabilization-final-minimap-publish-20261129 | 원본/바이너리 해시 확인, 활성27파일·ZIP CRC·사용자 저장 보존, 버전20261129_184706_499892 |
| stabilization-final-minimap-release-20261129 | 실제 교체한 Shipping EXE 실행, 실패0/정상 종료/사용자 저장 불변 |

모든 이번 실행에서 CPU 보호 중지 없음. package result.json의 Development+Shipping 패키징87.16초/종료0/소스 불변 확인. 실제 Shipping runtime.json은 각 MamaCityBlender/PackageReview/<라벨>/Saved/Automation/Review 아래, 실행 영수증은 프로젝트 Saved/Automation/Review/<라벨>-result.json이다.

## 기존 완료 근거 · 이번 재실행으로 세지 않음

- ST-001 수정 전 자동 저장 보호2개 실패, ST-002 Inventory.Serialization 실패, ST-003 추격 종료 속도 새 검사 실패를 먼저 재현했다. 복구 체크포인트 SeaStabilizationCheckpoints/20261129_171740의92파일 SHA256 보존.
- 수정 후 unit3 suite/checkpoint28/balance48/drone61/movement157/audit16/escape17/experience13/presentation249/input6/exploration29/lobby248 및6개 JS 검사 통과. 상세 증거는 기존 stabilization-* 라벨을 사용한다.
- ST-014: 현재200초 공격→100초 저장 로드에서28개 중3실패를 재현. 성공 로드의 transient만 초기화한 뒤 checkpoint28/drone61/balance48 통과. 실패 로드·자원·저장 ID·드론 선택/쿨다운은 유지했다.
- 실제 렌더28개에서 E 수리4상태, 산소 경계, 서식 개체의16m 감지/접근, 점진 귀환·최고270cm/s, 조준 시 원본 모션 pose/action 동시정지 확인.
- 실제76화면 투어: static1235+skeletal21 컴포넌트,23실내,72상호작용, 빈재질0/초기 Movable 경고0. 메시/웨이트/스켈레톤 미변경. 작은 접촉면·UV·노멀의 정밀 품질 검수로 확대 해석하지 않는다.
- 정상 자원 자동363.36초/1,291.20m/승리, 사망·포기0, 체력65·산소101.15·배터리17.99초. 무적/순간이동/무료자원 없음. 자동 목표/정확한 QTE가 있는 낙관적 시험이다.
- 기존 Windows 직접 입력으로 자동·수동 저장, 화물, E 승선/저장, W/V, 탈출 실패/버튼 재시도/A·D/승리/종료 확인. 메뉴1024×768/1280×720/1600×900에서 잘림 없음. 수동 전체 완주·모든 화면·울트라와이드 검증은 아니다.
- 원본 에디터 참조 수집: 저장맵969액터/72고유메시/314의존 패키지, 끊어진 /Game 참조0·빈재질0. 맵 밖 크기0 잔여 액터1개는 시각 결함으로 단정하지 않고 보존했다.

## 남은 검수

처음부터 끝까지 수동 완주, 실제 청취, 전체 화면/모달·비율, 장시간 메모리/반복 재시작, 복잡한 동굴 수동 귀환과 반복 포커스 전환은 미완료다. CPU Job 제한과 짧은 fixture를 일반 무제한 성능/누수 없음으로 보고하지 않는다. 최신 조건과 수치는 REVIEW_REPORT.md를 따른다.

ST-020 빈 저장 후속: test_savepoint_menu.js에서 빈 저장 목록·안내 문구·new 시작 버튼 확인, app.js 문법 검사 통과. 사망 화면에도 동일한 새 시작 버튼 표시. UI만 수정, 패키지는 아직 반영하지 않음.


## ST-051b 탈출 연출 확정안 · 20261209_022219_918777
- 에디터: escape 28, consistency 61, editorverify, repairsense 28, finale 25(짓눌림·피·사망 판정 포함), departprobe 충돌 0, JS 2개 + 문법 검사 통과.
- 패키지: Development consistency 61, Shipping finale 25 · repair 14 bool 검사, 활성 배포 finale 25(--release). 실제 Shipping EXE 해시 6CEC85ADBD79가 PackageBuild와 활성 배포에서 일치, ZIP 02:22 갱신, 사용자 저장 보존.
- FFmpeg 확인: Tools/QA/film_check.py로 출항 8.25초(61프레임) 영상·타일 확인.
- census: 기존과 같은 Review timeout(탈출 전 단계, 무관·보류).

## ST-052~055 · 20261209_st052_055
- 에디터: escape 29, consistency 61, repairsense 28, balance 48, servicehub 41(node CDP), departprobe 충돌 0, finale --film 35, 실내 census layout PASS, JS 테스트 8개.
- FFmpeg: 입구 번쩍임 2.89초(21프레임), 출항 8.24초(60프레임) — 탈출 중 빛기둥 숨김 확인.
- 육안: 입구 entry_00~22, 실내 inside, 몬스터 근접(rigreview) 비늘 확인.
- census: 기존과 같은 Review timeout(무관·보류).
- 패키지: Development consistency 61, Shipping repairsense·finale shots 통과, releasepublish 후 활성 배포 --release 통과. Shipping EXE 해시 A020F7415356이 PackageBuild·Build/Windows·ZipTest·ZIP 내부에서 일치, ZIP 19:48 갱신(1303MB), 사용자 저장 보존.

## ST-056 · 20261209_st056
- 에디터: escape 29, consistency 61, repairsense 29(새 검사 bay_refills_reserve_tanks_after_full_oxygen), balance 48, servicehub 41, finale 35, departprobe 충돌 0(셔터 아랫변 923).
- FFmpeg: 출항 phase 1 8.15초 61프레임 — 탑승 시 INTERIOR_CUTAWAY inside=0(phase=4), 외부 컷 벽 불투명·셔터 지붕 아래로 말림 확인.
- 촬영: propsvisual 해초 은신 6·드랍 원경 3(45 m 거리 빛기둥 보임)·장비 책상 2.
- 패키지: Development consistency 61, Shipping repairsense·finale shots, 활성 배포 --release 통과. Shipping EXE C5615424D300이 PackageBuild·Build/Windows·ZipTest·ZIP 내부 일치, ZIP 21:28 갱신, 사용자 저장 보존.

## ST-057 · 20261209_st057
- 에디터: escape 29, consistency 61, repairsense 29, balance 48, servicehub 41, finale 35, propsvisual PASS(PROPS_CHECK hides=14, STUN_CHECK PASS blind 4.71 · 배터리 120→108).
- 촬영: 평소 드랍은 45m에서 작은 바닥 빛만, 드론 보급 탐색 시 빛기둥 확인. 근거리 바닥 발광 원판 확인. 기절 괴물 위 '눈 멂' 게이지 확인.
- 패키지: Development consistency 61, Shipping repairsense·finale shots, 활성 --release 통과. M_FloorGlow·Plane 쿡 확인. Shipping EXE 23A2B36DA969이 PackageBuild·Build/Windows·ZipTest·ZIP 내부 일치, ZIP 22:14 갱신, 사용자 저장 보존.

## ST-058 · 20261210_st058
- 에디터 escape 29, consistency 61, repairsense 29, balance 48, servicehub 41, propsvisual·layoutvisual PASS(입구·아이템 빛기둥 없음 촬영 확인).
- 패키지 Development 61, Shipping·finale shots, 활성 --release 통과. EXE EED6E448CB12 4곳 일치, ZIP 12-10 15:28, 저장 보존.

## ST-059 · 20261210_st059
- EXPLORE_CHECK PASS layout: lots 205, changed 71, vacant 30, sameSeed 1, diffSeed 1, roadHits 0, outside 0, 구역 최소 유지 73%. EXPLORE_CHECK PASS fog: grid 190, 저장 왕복 1, 모서리 숨김 1, 반경 5000/드론 10000.
- 에디터 escape 29, consistency 61, repairsense 29, balance 48, servicehub 41, finale 35, drone 62, experience 13(피격 검사 위치 수정 후), checkpoint 34, unit 3, propsvisual PASS.
- 촬영: map_world(안개·발견 32곳·웨이포인트), waypoint_hud(화면 밖 화살표), lots_overhead 2.
- 패키지 Development 61(BUILDING_LAYOUT 실행 확인), Shipping·finale shots, 활성 --release 통과. EXE 81FDBDB7E1FC 4곳 일치, ZIP 12-10 16:13, 저장 보존.

## ST-060 · 20261210_st060
- UI_KEY_CHECK PASS: 인벤토리 TAB, 인벤토리 ESC, 일시정지 메뉴 ESC(게임 화면에 포커스를 둔 상태에서 Slate 키 1회 주입).
- 에디터 props 13, layout, escape 29, consistency 61, repairsense 29, balance 48, finale 35, experience 13, drone 62, checkpoint 34, unit 3, servicehub 41 통과.
- 패키지 Development 61, Shipping·finale shots, 활성 --release 통과. M_CutawayNeutral 쿠킹 확인. EXE 1CFB0C30EA0C 4곳 일치, ZIP 12-10 17:07, 저장 보존.

## ST-061 · 20261210_st061
- props 13(edge_dark 2컷: 바깥 검게), diver-comfort 42(flashlight-after 확인), presentation 263(장비 줍기 회귀 수정 후), layout, escape 29, consistency 61, repairsense 29, balance 48, finale 35, experience 13, drone 62, checkpoint 34, unit 3, servicehub 41 통과.
- 패키지 Development 61, Shipping·finale shots, 활성 --release 통과. EXE C1A3AC3AE35D 4곳 일치, ZIP 12-10 18:11, 저장 보존.

## ST-062 · 20261210_st062
- 진단: SUB_BETWEEN으로 부속품 4개 확인 → SUB_FITTINGS_SEALED 4/4, 부속품 위치가 선체 안·표면으로 이동. FilmCheck/subwalk.mp4(전: 노란 사물함 문·파란 격납 문 공중) / subwalk2.mp4(후: 없음).
- balance 49, consistency 63(hide/light_off_releases_pursuit_immediately 포함), repairsense 29, props 13, layout, escape 29, finale 35, experience 13, drone 62, checkpoint 34, presentation 263, unit 3, diver-comfort 42, servicehub 41 통과.
- 패키지 Development 63(SUB_FITTINGS_SEALED 4/4), Shipping·finale shots, 활성 --release 통과. EXE A69AD59CCE8F 4곳 일치, ZIP 12-10 19:32, 저장 보존.

## ST-063 · 20261210_st063
- 1인칭 전용·컷어웨이 제거·이동/시선 분리·1인칭 팔 동작 7종(FP_*). 게임 화면 촬영 fp_* 9컷, FFmpeg Saved/Automation/Review/FilmCheck/fpfilm.mp4.
- escape 29, consistency 63, repairsense 29, balance 49, finale 35, experience 10(정비소 벽 투명 검사 3개 삭제), drone 62, checkpoint 34, presentation 263, unit 3, layout, diver-comfort 42, servicehub 41 통과.
- 배포 문제 원인: PackageBuild 스테이징에 원본에서 지운 테스트 소스 3개가 남아 패키지 컴파일 실패(이전 EXE 유지) → 스테이징에서 삭제. 1인칭 동작 폴더가 쿡에서 빠짐 → DefaultGame.ini DirectoriesToAlwaysCook에 /Game/IntegratedCity/Player/FirstPerson 추가.
- 패키지 Development 63(FirstPerson 로드 실패 0), Shipping·finale shots, 활성 --release 통과. EXE 3EE7E0ACC7DE 4곳 일치, ZIP 12-10 21:26, 저장 보존.

## ST-063b · 20261210_st063b
- 1인칭 손: 동작 없을 때 visible=0, 동작 중 visible=1. 손전등 원뿔 fp_* 화면 확인.
- 정비소 문 BAY_GAP: 닫힘 틈 0곳, 열림 남쪽 1840·동쪽 80(기존과 동일). servicehub 45(문 4검사 추가), finale 35, escape 29, consistency 63, repairsense 29, balance 49, experience 10, drone 62, checkpoint 34, presentation 263, unit 3, layout, diver-comfort 42.
- 패키지 오류(SetActorLabel 에디터 전용) 수정 후 Development 63·Shipping·finale shots·활성 --release 통과. EXE DDA4D6A77D9B 4곳 일치, ZIP 12-10 22:38, 저장 보존.

## ST-064 · 20261210_234959_638816
- 1인칭 팔 리그 재작성(해석 IK·손 2축·팔뚝 비틀림), 손전등 손 고정·조명 채널 1. Blender 7클립 손목 오차 0cm, fpimport 7개, propsvisual fp_* 10컷 gripped=1(게임 손목·손전등 위치 = Blender 값 1cm 이내), FFmpeg FilmCheck/fpfilm064.mp4 13.2초.
- diver-comfort 42, finale shots 25, 패키지 Development consistency 63(FirstPerson 로드 실패 0), Shipping diver-comfort·finale shots, 활성 --release 통과.
- releasepublish 20261210_234959_638816: EXE 19398028C730 Build·ZipTest·PackageBuild 일치, ZIP 12-10 23:50(검증 89파일), 저장 보존. 백업 EscapeSeaRelease/ReleaseBackups/20261210_234959_638816.
## ST-065 · 20261211_030443_436932

- Blender와 Unreal에서 7개 클립의 손목 최대 굽힘 31.28° 이하를 확인했다. 기존 줍기 최대 꺾임은 71.8°였다. 맵 재로드에서 장식용 액터 86개 제거를 확인했다.
- 에디터 `st065_editor_fp`, Development 정비소 `st065_hub_dev_click` 45검사, Shipping `st065_ship_fp`, 활성 배포 `st065_release_fp` 통과. 공개 배포 파일은 4경로에서 일치하고 사용자 저장은 보존됐다.
- `FilmCheck/FirstPersonFilm.mp4`는 활성 Shipping에서 촬영한 9.23초 41프레임이다. 오리발과 용접기 획득, 손전등·상자·금고·수리 자세가 담겼다.

## ST-066 · 20261211_034714_376188

- 새 1인칭 장갑 2개와 동작 7종 임포트. 에디터 및 Shipping에서 두 장비를 145cm에서 획득하고 171cm에서 상호작용이 비활성화되며, 습득 순간 장비가 손에 들리는 것을 확인했다.
- Development 일관성 63검사 통과. 195cm 회수 경계 직전·정확한 경계·직후를 검사했다. Shipping 및 활성 EXE에서 수리 세 단계의 선체 프레이밍, 정비소 내부 카메라, 1인칭 복귀 통과.
- 활성 EXE·Paks가 패키지 및 ZIP 두 경로와 일치한다. 사용자 저장 보존. 영상은 `FilmCheck/ST066_Gloves.mp4`, `FilmCheck/ST066_Repair.mp4`에 있다.

