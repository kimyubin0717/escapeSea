# Escape Sea · 20261129_204034_059515

## 이번 버전

- 시작/사망 화면에서 최근 저장 기록10개와 최신 자동/잠수함 저장을 시간·지역·수리 단계로 선택한다.
- 저장이 없으면 안내와 ‘처음부터 다시 시작’ 버튼을 표시한다. 기존 저장 파일은 호환한다.
- 잠수함과 부속·수리/승선 표식을 정비소 안쪽으로3.5m 이동해 입구 공간을 넓혔다.
- 건물 가림에 반응하는 근접 카메라, 어두운 기본 밝기/관리자 밝기 선택, 강화된 손전등, 정비소 자원 회복 및 기존 안정화 수정도 포함한다.

Development·Shipping 패키징, 저장 회귀34개, 실제 Shipping의 수리/회복/감지·에디터 연결·활성 EXE/ZIP 검사를 통과했다. 수동 전체 완주·청취·장시간 메모리 검수는 별도 미완료다. 상세 기능은 FEATURES.md, 검증 조건은 TEST_RESULTS.md를 따른다.

## 프로젝트 받기

UE5.7 C++ 프로젝트다. `Content`, `Source/SourceArt`의 모델·리깅·애니메이션 원본, 맵·재질·텍스처·오디오·UI와 `Source/mama`, `Config`, 도구 및 현재 문서를 함께 포함한다. 바이너리는 기존 Git LFS 방식으로 업로드한다.

```powershell
git lfs install
git clone https://github.com/kimyubin0717/escapeSea.git
cd escapeSea
git lfs pull
```

필요한 버전 태그를 선택한 뒤 `git lfs pull`을 다시 실행한다. LFS 포인터만 있는 다운로드로 모델이 없다고 판단하지 않는다. UE5.7과 C++ 빌드 도구를 준비해 `mama.uproject`를 연다. 원본 수정/빌드는 LIVE_PROJECT_RULES.md와 Tools/README.md를 따른다.

`Saved`, `Intermediate`, `DerivedDataCache`, 생성된 `Binaries`, 개인 저장·설정, 임시 파일·로그·IDE 캐시·과거 촬영 자료와 `_Archive`는 포함하지 않는다. 캐시와 바이너리는 각 PC에서 다시 생성한다.
