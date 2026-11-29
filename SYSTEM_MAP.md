# 시스템 연결 지도

단위 주의: UE 월드 거리는 cm. 현재 Mk2 이동 경계 반폭은 23650×CityScale cm이며 약500m 지형의 가장자리 안전 여유를 둔다. 공용 Abyss::MapScale=0.55는 구형 배치 변환에도 쓰이므로 실제 18/30/35/45m 감지 거리에 다시 곱하지 않는다. 잠수부 기존 root100/미터 본 보정은 승인 리그 상태로 보존한다.

실제 저장맵 집계: 일반 건물21(로비16+항만청1+창고2+은행1+시장1), 동굴·정비소2를 포함한 roof/실내 레코드23. 따라서 기획의 ‘건물21’과 CityInteriors23을 중복 건물 버그로 오판하지 않는다. EscapeSeaRoadLight 태그75 확인.

현재 맵에 ACodingTest/AMyActor/Addddddd 배치는 없고 정의 밖 런타임/Config 호출도 발견되지 않았다. 전체 Content의 직렬화 참조 확인 전에는 해당 UCLASS를 삭제하지 않는다.

추가 기능 ST-016~019: 카메라는 AbyssDiver의 SpringArm(ECC_Camera/24cm probe), 3m 이내 OwnerNoSee와 UpdateBuilding의 실내 Camera 응답에 연결된다. 밝기 설정은 experience.js의 darkLighting localStorage → controls 브리지 → Experience.bDarkLighting → 카메라 노출/OceanLight/DiveGlow 순서다. 원본 밝기는 authored 조명 경로를 사용한다. 정비소 회복은 GameMode.Tick의 기존 IsInRepairBay 판정으로 산소8/체력4/배터리6초를 초당 회복하며, 밖에서는 기존 소모로 돌아간다.

정비소/부속52개를 서쪽1800cm 이동한 맵이 현재 원본이다. 컨테이너3개 간섭 정리와 고립 테트라포드5개 제거 포함. 초반 장비는 AbyssPlayerSpawn 상대 위치, SAVE는 기존 선체 기반 탐색, 실내 입구는 지붕 bounds 기반이므로 함께 따라간다. 변경/재적용 방지는 ComfortUpdate/layout-applied.json을 기준으로 한다. fix_comfort_layout.py를 다시 실행하지 않는다.

2026-11-29 최초 진단. 원본은 이 프로젝트이며 외부 Build/Package는 산출물이다.

| 소유자 | 역할·직접 연결 |
|---|---|
| Config/DefaultEngine.ini | Harbor_Mk2 기본 맵, /Script/mama.AbyssGameMode |
| AAbyssGameMode : AGameModeBase | 진행 상태·자원·Sites·수리·AI·탈출. Cargo/Conditions/Experience/DroneSupport 컴포넌트 소유 |
| 기본 GameStateBase | 독자 GameState 구현 확인 안 됨. 단일 플레이의 실제 상태 소유자는 GameMode. 분리 자체를 위해 재작성하지 않음 |
| AAbyssController | 입력 및 UAbyssUIComponent 소유, GameMode/잠수부 호출 |
| AAbyssDiver : APawn | 수동 충돌 이동·카메라·메시·클립 전환. CharacterMovement/NavMesh 기반이라고 가정하지 않음 |
| UAbyssBlendAnimInstance | C++ 클립 블렌딩. Animation Blueprint/StateMachine 필수 사용을 가정하지 않음 |
| AAbyssHUD + UIComponent | Slate WebBrowser/Content/UI HTML·JS↔HandleAction/SendState. 일반 UMG Widget만 검사하면 누락됨 |
| FAbyssSaveService | 자동/수동 슬롯, JSON 검증→안전 위치→상태·화물·드론·월드 표시 복원 |
| UAbyssInventoryComponent | 7×7 화물·ID·배치. Inventory[4] 수량과 Sync/Restore 일치 필요 |
| World/AbyssWorld.cpp | 배치 태그→실내·Sites·몬스터·장비·수리 메시 연결 |
| AI/AbyssHunters.cpp | 시야·청각→기억→목표/충돌 이동→애니메이션/공격. 순찰 홈과 추격 범위가 다름 |

초기화: GameMode 생성 기본 클래스/컴포넌트 설정→BeginPlay Super→BuildSeafloor/BuildImportedCity→Drone Initialize→해치 인덱스→자원/화물/상태→스폰→Checkpoint→Experience→수리 모델→WorldReady→CEF ready/loading gate→입력·진행.

Tick: 로딩 gate/검수→메뉴·드론 선택 gate→탈출 분기→생존/상태/화물/실내/튜토리얼→수리→크라켄/헌터→드론. 잠수부·메시 애니메이션은 별도 tick이므로 정지 정책을 함께 검증해야 한다.

명시적 중복 상태: Inventory 수량과 Cargo 배치, Repaired와 월드 메시, bMenu/bPauseMenu/bHasStarted, 추격 기억과 애니메이션 AttackEnds. 각 소유자를 유지하며 교차 불일치를 검사한다. Blueprint·에셋 전체 참조는 Editor Asset Registry 진단 후 확정한다.

저장 복원의 commit 지점: JSON/수량/화물/안전 위치 검증이 모두 성공한 다음 Elapsed·자원·진행을 적용한다. 과거 시계로 돌아가므로 AI AttackEnds, CavePatrols/StreetLightInterests 예약과 저장하지 않는 은신·추격·누락부품 안내·잠수부 일회 동작을 비운다. Conditions/Experience/Drone은 각 Restore 경로로 저장 상태를 복원한다. 저장에 없는 transient를 예전 실행의 상태로 남겨두지 않는다. 실패한 로드에서는 이 초기화를 수행하지 않는다.

ST-020 저장 기록: FAbyssSaveService가 기존 슬롯 저장 성공 후 해당 저장 경로의 History/<자동슬롯이름>에 최근10개 스냅샷을 보관한다. SavePath의 기존 검수 격리를 그대로 따른다. UI saves.history → 시작/사망의 저장 시점 선택 → loadpoint action → GUID 검증 → 기존 LoadRun 안전 검증/복원이다. SaveHistory 요약은 메뉴/사망에서만 캐시 갱신한다. ST-021의 현재 선체와 수리/승선 표식은 기존 정비소 이동에 더해 Y+350cm이며, 지붕·시작 위치는 추가 이동하지 않았다. 근거 SavePointSelection/submarine-inset.json.

