# Escape Sea 음향 배치

제공된 음악은 음량을 낮춘 반복 배경음으로 사용한다. 효과음은 수중 장비의 짧은 기계 반응과 낮은 공명으로 구성하고, 잔향은 짧게 유지한다. 메뉴 피드백은 작고 짧게, 실패·피격은 낮고 둔하게, 획득·수리 완료는 상승하는 장비 신호로 구별한다. 반복 입력은 동일 소리를 겹치지 않도록 제한한다.

| 파일 | 재생 위치 | 설계 |
|---|---|---|
| `ui_confirm.wav` | 시작·설정·조작안내·돌아가기 메뉴 버튼 | click, 0.12초, -3반음, -20dB |
| `pickup.wav` | 부품 QTE 성공, 오리발·용접기 획득 | pickup, 0.45초, -5반음, -12dB |
| `oxygen_use.wav` | Q 산소통 사용, 산소 보급품 획득 | magic, 0.65초, -14반음, -15dB |
| `battery_charge.wav` | 손전등 배터리 보급 | electric, 0.55초, -8반음, -14dB |
| `flashlight.wav` | F 손전등 켜기·끄기 | click, 0.14초, -9반음, -16dB |
| `cache_open.wav` | 상자·부품 회수 QTE 시작 | collision, 0.45초, -6반음, -13dB |
| `qte_fail.wav` | QTE 실패·시간 초과 | collision, 0.65초, -11반음, -10dB |
| `repair_start.wav` | 잠수함 수리 시작 | electric, 0.7초, -6반음, -14dB |
| `repair_complete.wav` | 잠수함 수리 단계 완료 | sell, 0.85초, -5반음, -12dB |
| `diver_hurt.wav` | 잠수부 피격 | hit, 0.4초, -7반음, -12dB |
| `hide.wav` | 은신 시작·해제 | cave, 0.6초, +0반음, -20dB |
| `escape.wav` | 잠수함 탈출 성공 | sell, 1.4초, +0반음, -10dB |
| `failure.wav` | 잠수 실패 | magic, 1.2초, -20반음, -14dB |

배경음악: `Source/escape-sea-bgm.wav` (사용자 제공 MP3의 음량 조정본). 기본 음량: 음악 25%, 효과음 70%.

2차 제작: 수중 장비·충격음의 고역을 완화하고 DC·경계 클릭을 제거했다. 첫 제작본은 작업 기록의 `SoundFirstPass`에 보존했다.

2026-11-27 측정 검수: 효과음 13종의 true peak는 -24.5~-11.6dBTP이며, 시작은 무음이고 마지막 2ms는 -62.2dB 이하이다. 음악은 170.527초, -18.1 LUFS, -3.1dBTP이다. 파형·스펙트로그램은 `C:/Users/pkt10/SeaQA20261127/SoundReview`와 `MusicReview`에 보관했다. 실제 청취에 의한 음색·게임 내 상대 음량 평가는 미완료이다.

## 크라켄 탈출 연출 · 적용 / 검증 보류
- `emergency_alarm.wav`: 교대하는 잠수함 경보음. 완만한 어택과 짧은 선실 잔향으로 위험을 알린다.
- `hull_strain.wav`: 촉수 압박으로 선체가 휘는 저음 금속 마찰과 두 차례 충격.
- `steering_turn.wav`: 핸들을 꺾을 때 나는 작은 기계 래칫과 유압 마찰.
- `tentacle_release.wav`: 촉수 흡착이 떨어지는 연속 파열과 물살.
- `departure_engine.wav`: 잠수함 전동 추진기의 상승하는 회전음과 물살.
- `emergency_voice.wav`: 한국어 선내 방송: 비상, 외부 공격 및 좌우 조타 안내.

## 탐사 보조 드론 · 기존 효과음 재사용
- `pickup.wav`: 잔해 회수. 후보 생성은 한 번만 진행합니다.
- `repair_complete.wav`: 기능 선택 확정·드론 복구 완료.
- `qte_fail.wav`: 시야가 통하는 가까운 적의 드론 위험 경보. 재알림 간격 8초.
- `cache_open.wav`: 소음 유인 지점 도착 및 6초간 주기적 소음. 적은 드론의 지점을 조사합니다.
