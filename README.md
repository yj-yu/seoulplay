# AFTER RAIN | 비 온 뒤의 서울

을지로에서 문을 닫는 사진관의 마지막 필름을 찾아 나서는 싱글 플레이 3D 게임입니다. 주인공은 비 내리는 도심을 걷고, 쿠페를 몰고, 사진 뒤에 남은 주소를 따라갑니다. 이야기를 따라가거나 처음부터 자유롭게 달릴 수 있습니다.

## 시작하기

Node.js 22 이상과 Python 3 환경에서 `npm ci`, `npm start`를 실행하고 http://localhost:3000 을 엽니다. `npm run build`로 만든 `dist/index.html`은 다른 파일이나 인터넷 없이도 실행됩니다. 최신 Chrome 또는 Edge에서 하드웨어 가속과 WebGL 2를 켜세요. 성능이 부족하면 주소 끝에 `?low`를 붙여 반사 해상도와 표시 거리를 줄일 수 있습니다. 터치 기기에는 기본 적용됩니다.

| 조작 | 동작 |
| --- | --- |
| WASD, 방향키 | 도보 이동, 가속과 후진, 조향 |
| 드래그, 휠 | 카메라 회전, 확대 |
| F 또는 E | 승하차, 가까운 장소 조사 |
| Shift, Space | 달리기와 점프, 운전 중에는 부스트와 핸드브레이크 |
| C, P | 시점 전환, 정지 사진 모드 |
| M 또는 Esc | 지도, 설정, 일시정지 |
| R, V, U | 차량 호출, 도색, 보상금으로 엔진 개조 |
| T, J | 이야기와 자유 주행 전환, 자유 주행 배달 시작 또는 취소 |
| B, H, N | 음악, 소리, 비 전환 |

지도에 찍은 경유지는 다시 눌러 해제합니다. 목적지 근처에서 속도를 줄이고 내려서 안내를 따라가세요. 호박색 필름 7개가 곳곳에 있습니다. 장 완료, 현금, 차량 개조, 필름과 기록을 브라우저에 저장합니다. 새로고침이나 모드 전환 시 현재 장은 처음부터 진행합니다. 저장 공간 사용이 차단된 환경에서는 세션 동안만 유지됩니다.

## 범위와 제작

을지로3가 일대를 모티브로 한 가상의 도심입니다. 원본의 을지로, 충무로, 수표로, 마른내로 일부 교차점 간격을 바탕으로 도로를 직선화하고 주변을 창작했습니다. 실제 길 안내나 상점 정보로 쓸 수 없습니다. 시민, 교통, 날씨, 미션, 간판과 인물은 연출입니다.

- Three.js, WebGL 2, Web Audio, Blender로 제작했습니다. 별도 서버 계정이나 외부 API 키는 필요하지 않습니다.
- 캐릭터 원본을 다시 생성하려면 프로젝트 루트에서 `blender -b -P tools/rider.py`를 실행합니다. 테스트는 `npm test`로 실행합니다.
- 거리와 상점은 절차적으로 생성합니다. 실시간 평면 반사와 노멀 맵으로 물기와 노면을 표현합니다. 음향과 음악은 실행 중 합성합니다.
- [데이터와 라이선스](NOTICE.txt)

## Data credits

Street spacing from Overture Maps, © OpenStreetMap contributors, [ODbL 1.0](https://www.openstreetmap.org/copyright). The source extract is included in `assets/euljiro.json`. See [NOTICE.txt](NOTICE.txt) for provenance and third-party terms.
