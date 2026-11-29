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

