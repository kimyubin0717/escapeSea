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
