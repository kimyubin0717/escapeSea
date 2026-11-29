# 도구 준비 확인 · 2026-11-28

대상: 이 폴더의 mama.uproject, EngineAssociation 5.7.

| 항목 | 확인 결과 |
|---|---|
| 로컬 코드모드 | 현재 대화에서 search 호출 성공. servers.json에는 Unity와 Blender만 등록됨. Unreal 검색 결과 없음 |
| Unreal MCP | 현재 대화와 로컬 코드모드 설정에 없음. 실시간 Editor MCP 연결은 준비 완료로 표시하지 않음 |
| Unreal 기본 작업 경로 | 프로젝트 PythonScriptPlugin, EditorScriptingUtilities 활성화 확인. 기존 C++ CLI 및 Unreal Python 작업 방식 유지 |
| CUDA | RTX 5060, 드라이버 610.88, Toolkit 13.2, torch 2.15.0+cu132 확인 |
| CUDA 실행 검사 | GPU 소형 텐서 제곱 결과 일치. cuda.is_available=True, bf16 지원 True |
| 게임·코드 스킬 | Sakurai 및 Ponytail full 읽기 완료 |
| Blender 스킬 | blender-core, blender-modeler, blender-asset-qa를 포함해 총 29종 폴더 존재 확인. 실제 모델 작업 시 해당 스킬을 읽고 MCP 연결 확인 |
| Unity 작업 스킬 | .claude/skills/unity-mcp-orchestrator를 .codex/skills에 복사. 다음 턴부터 스킬 발견 대상으로 사용 가능. Unity 서버 활성화나 실행은 하지 않음 |

CUDA 명령은 C:/Users/pkt10/cuda-dev/bin의 cudapy.cmd, nvccw.cmd, cuda-check.cmd를 사용한다. GPU 검사 시 VRAM은 약 4765/8151 MiB 사용 중이었으므로 큰 작업 직전에 다시 확인한다.

이 준비 작업에서 게임 소스·에셋·저장 데이터·전역 MCP 설정·드라이버는 변경하지 않았다. 엔진 실행, 전체 빌드, 벤치마크, 플레이 검수는 수행하지 않았다. 설치 폴더 존재는 스킬의 실제 실행 검증을 뜻하지 않는다.
