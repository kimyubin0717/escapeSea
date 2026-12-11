## ST-040 완료 · 최종 포획 연출·첫 F 입력 · 20261202_225644_453605

기존 촉수/크라켄 메시와 승인된 모션 유지. 엔진 Cylinder를 휘어 실제 리그 뿌리와 기존 감싸기 촉수 사이를 연결한다. M_KrakenGripSkin_001에 spline 사용 및 어두운 적색(.045,.006,.009), roughness .78을 반영했다. 맵 파일·사용자 배치 변경 없음.

## ST-039 잠수함 내부 조립 · 2026-12-02

기존 Reviewed SM_Sub2/SM_Sub2_Interior Blender 원본을 MCP로 시각 확인했다. 메시 형상/재질은 변경하지 않았다. Harbor_Mk2 맵의 Nautilus 내부 부품이 선체에서300cm 떨어져 있어 선체 transform과 일치시켰다. 내부 자식 LockerDoor/PowerLever만 함께 이동했고953액터를 보존했다. 선체 원점 공유 및 기존 attachment 유지 검증: Cockpit20261202/assembly.json, source-runtime.json 및 패키지 FinaleReview/runtime.json.

## ST-038 완료 · 20261202_173209_793169

사용자 위치/회전/크기는 유지. 저장/드론 TargetPoint2개와5개 가로등 조명만 이동/부모 연결, 나머지949액터 transform과 전체 태그 보존 확인. 메시/재질 재임포트 없음. 현재 맵을 저장·재로드·패키지로 검증했다. 근거: PROGRESS.md 및 UserLayout20261202/completion.json.

---

## ST-032~037 완료 · 20261202_164605_730539

ST-032 정비소6메시(6462tri)와 M_ServiceHub_Signal 발광 재질을 원본 Mk2맵·배포 20261202_164605_730539에 연결했다. Blender QA 오류0, FBX 크기 왕복 확인. 지붕 ground_z9.35m는 공유 원점의 조립 모듈이므로 수용했다. 저장 단말기3.75m, 정비소 바닥 약29.9×29m. UE native set_material과 명명된 Rotator 인수를 사용해 방향/재질 문제를 수정했다. 원본/Shipping/활성 EXE 표지·메뉴 화면 확인. 기존 RepairBay3패키지·승인 잠수부 에셋 보존. 근거: ServiceHub20261202/completion.json 및 blender-qa.json, applied.json.

---

## ST-029~031 · 20261202_000654_000719

모델/메시/리그/웨이트/애니메이션 에셋과 GUID는 변경하지 않았다. `SwimIdle`, `Swim`, `SwimFast`, 원본 Pickup의 런타임 선택/재생속도만 조정했다. 도로 드랍은 기존 `SM_ScubaTank`·`SM_Battery`를 재사용하는 런타임16개 풀이다. `AbyssRoadSupplySpans.h`는 현재 승인 도로 영역 좌표이며 도로 변경 시 후보 검수가 필요하다.

# 에셋 관리·진단

이번 안정화에서 .blend/.uasset/.umap과 승인 리그·메시·웨이트는 편집하지 않았다. `SM_RepairBay_Gantry`는 저장맵 태그를 다시 제작하지 않고 BuildImportedCity에서 기존 실내 wall/cutaway에 런타임 연결한다. 따라서 저장맵의 read-only 태그 수집만 보면 실내 태그가 없는 것이 맞으며, 실제 작동은 experience13과 Census 정비소 두 방향으로 확인한다. 열린 상자 root도 초기화 시 이동 직전에 Movable로 바꾼다. 에디터 기본 Static 값만 보고 재임포트하지 않는다.

최신 읽기 전용 에디터 수집: `Saved/Automation/Review/Stabilization/editor-links.json`. 969액터/72고유메시/314의존패키지, 끊어진 패키지0·빈재질0, API 한계0. 배치 Blueprint0이며 런타임 C++ 동적 생성은 별도 검사한다. 맵 바깥 빈 StaticMeshActor_133 1개는 크기0/사용처 미확정이라 삭제하지 않았다.

2026-11-29. 이 문서는 Unreal Asset Registry의 대체물이 아니다. 실제 Editor 조회 결과와 렌더 증거를 연결한다.

| 그룹 | 현재 기준 | 보존·검증 |
|---|---|---|
| 맵 | /Game/IntegratedCity/Maps/Access/LV_AbyssalCity_Dense_Streetscape_IntegratedCity_Harbor_Mk2 | 월드 전체 재생성 금지, 배치 태그/ID 유지 |
| 잠수부 | /Game/IntegratedCity/Player/Meshes/SK_Diver | 승인 형상·스켈레톤 유지 |
| 집기 | 같은 폴더 SK_Diver_Anim_Armature_DV_Pickup | GitHub 원본, GroundPickup 대체 금지 |
| 잠수함 | /Game/IntegratedCity/NautilusMk2/Meshes/SM_Sub2 및 SM_Sub2_Interior, _Repaired 쌍 | Repaired 단계별 모델/조명, 저장 복원 확인 |
| 몬스터 | CreatureAnimations + ExplorationHomes + ExtraHunters | 실제 렌더·이동·공격·귀환 함께 검사 |
| UI | Content/UI | CEF 화면과 브리지·입력 검사, UMG만 검사하지 않음 |
| 제작 원본 | Source/SourceArt | 해당 모델 수정시에만 Blender MCP/스킬/QA 적용 |

최초 진단에서 전체 UV/노멀/웨이트/피벗 품질은 미검증이다. 이전 20개체/1,065자세 검수는 이전 증거로 유지하며 이번 실행 결과로 세지 않는다. 후보 미사용 잠수부 사본 15개는 삭제 보류. 참조 없는 에셋도 동적 C++ 경로/cook 포함 여부를 확인한다.

후속 ST-016~019는 모델/리그/스켈레톤/모션을 수정하지 않았다. 현재 Mk2 맵에서 정비소/부속52개와 컨테이너3개 transform 이동, 고립 Offshore marker 테트라포드5개 actor 제거만 반영했다. 공유 StaticMesh 에셋은 보존했다. 배치 명세와 복구는 Saved/Automation/Review/ComfortUpdate이며 재적용하지 않는다.

## 2026-11-30 · 최종 탈출/정비소/UI

원본 Harbor_Mk2의 잠수함/서비스 표식 중앙 정렬, 남쪽 셔터 높이와 탱크랙 배치를 변경하고 저장·재로드했다. 해치 부속 4개에 출항 동반 이동 태그를 연결했다. 세부 전후 위치/기존 태그는 `FinaleUpdate/bay-applied.json`, 복구 맵은 `SeaStabilizationCheckpoints/Finale20261130`에 보존한다. UI는 GitHub 79acbcc의 테마/글꼴/이미지를 통합했고 10개 LFS 원본 SHA-256은 `FinaleUpdate/ui-integration.json`에 기록했다. 기존 모델·리그·모션·GUID와 저장 ID를 유지했다.

## 2026-12-01 UI 파일 동기화

GitHub 3316a06의 변경 31개: 장비 이미지·NanumPen 글꼴/라이선스·결과 WebM 3개·HTML/JS/CSS. 신규/수정 LFS 이미지 17개 검증. 기존 맵·메시·리그·애니메이션 에셋/GUID 보존. 전후 UI 및 원본 해시는 `GitHubUI20261201/integration.json`과 `Before/Content/UI`를 따른다.
## ST-065 · 장식 소품 및 1인칭 클립

Harbor_Mk2 맵에서 배치 액터 86개를 제거했다. 해당 액터와 원본 맵 복구 자료는 `Saved/Automation/Review/ST065/remove.json`과 `Before`에 있다. `FP_*` 애니메이션 7개를 기존 잠수부 스켈레톤에 제자리 임포트했다. 기존 메시는 33,280 tris, 기존 스켈레톤은 23본이다. 확인용 뼈 각도는 `ST065/asset-reload.json`에 있다.

## ST-066 · 1인칭 장갑

전용 `SK_Diver_FP`와 별도 스켈레톤, 장갑 재질 3종, 동작 7개를 `Content/IntegratedCity/Player/FirstPerson/Articulated`에 추가했다. 장갑당 19,324 tris이며 양손 손가락 관절 30개, 장비 파지 뼈 1개를 사용한다. Blender 검수는 `Saved/Automation/Review/ST066/glove-qa.json`과 다각도 리뷰 시트에 있다. 게임 머리 높이에 있는 스킨드 소품이라 바닥 기준 높이 경고는 의도된 바인드 위치로 처리했다.

