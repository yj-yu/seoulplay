# SeoulPlay

서울 25개 구의 도로와 지형을 탐험하는 PC 싱글 플레이 게임입니다. 강남역에서 운전대를 잡고 34개 지역의 필름 배달과 한남대교, 강남, 여의도, 광화문 스프린트에 도전하세요.

![Windows 실행판의 여의도 주행 장면](docs/pc-city-sprint.jpg)

[독립 실행판 빌드](Unreal/Desktop/README.md) · [조작법](Unreal/Desktop/PLAY.txt) · [UE 5.6 프로젝트](Unreal/README.md) · [서울 지도](Unreal/Art/SeoulMap.png) · [지도 출처](Unreal/Content/Seoul/Attribution.txt)

Windows와 Linux 독립 실행판은 SDL2와 OpenGL을 사용합니다. Windows 실행 파일은 Wine에서 구동해 확인했습니다. Unreal Engine 5.6 프로젝트에도 같은 C++ 주행, 교통, 배달, 스프린트 코드를 연결했습니다. UE 빌드와 에디터 화면은 아직 확인하지 못했습니다. 저장소에는 소스와 빌드용 에셋이 들어 있습니다.

## 웹판 · AFTER RAIN

을지로에서 문을 닫는 사진관의 마지막 필름을 찾아 나서는 싱글 플레이 3D 게임입니다. 주인공은 비 내리는 도심을 걷고, 쿠페를 몰고, 사진 뒤에 남은 주소를 따라갑니다. 이야기를 따라가거나 처음부터 자유롭게 달릴 수 있습니다.

![충무로의 비 젖은 거리와 플레이어 차량](docs/drive.jpg)

## 웹판 시작하기

Node.js 22 이상과 Python 3 환경에서 `npm ci`, `npm start`를 실행하고 http://localhost:3000 을 엽니다. `npm run build`로 만든 `dist/index.html`은 다른 파일이나 인터넷 없이도 실행됩니다. 최신 Chrome 또는 Edge에서 하드웨어 가속과 WebGL 2를 켜세요. 성능이 부족하면 주소 끝에 `?low`를 붙여 반사 해상도와 표시 거리를 줄일 수 있습니다. 터치 기기에는 기본 적용됩니다. 빌드 후 `python3 tools/package.py`를 실행하면 조작 설명과 출처를 포함한 `dist/AfterRain.zip`이 만들어집니다.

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
| G | 자유 주행에서 잔상 추격 시작 또는 중단 |
| B, H, N, L | 음악, 소리, 비, 심야 조명 전환 |

지도에 찍은 경유지는 다시 눌러 해제합니다. 목적지 근처에서 속도를 줄이고 내려서 안내를 따라가세요. 호박색 필름 7개가 곳곳에 있습니다. 장 완료, 현금, 차량 개조, 필름과 기록을 브라우저에 저장합니다. 새로고침이나 모드 전환 시 현재 장은 처음부터 진행합니다. 저장 공간 사용이 차단된 환경에서는 세션 동안만 유지됩니다.

## 자유 주행

- 잔상 추격에선 사진 속 파란 차를 쫓습니다. 80초 동안 30m 이내에서 따라간 시간이 총 12초가 되면 4만 원을 받습니다. 유령 차량은 다른 차를 통과합니다.
- 심부름을 받으면 지도에 배달지가 표시됩니다. 도착 보상은 1만 5천 원입니다. 난이도를 낮추고 싶으면 먼저 배달이나 필름 수집으로 개조 비용을 모으세요.
- 터치 조작은 왼쪽 스틱, 오른쪽 버튼과 화면 드래그를 사용합니다. 오른쪽 위 메뉴에 미션 전환과 조명, 개조, 자유 주행 활동이 있습니다.

![잔상 추격 중인 차량](docs/echo.jpg)

## 범위와 제작

을지로3가 일대를 모티브로 한 가상의 도심입니다. 원본의 을지로, 충무로, 수표로, 마른내로 일부 교차점 간격을 바탕으로 도로를 직선화하고 주변을 창작했습니다. 실제 길 안내나 상점 정보로 쓸 수 없습니다. 시민, 교통, 날씨, 미션, 간판과 인물은 연출입니다.

- Three.js, WebGL 2, Web Audio, Blender로 제작했습니다. 별도 서버 계정이나 외부 API 키는 필요하지 않습니다.
- 캐릭터 원본을 다시 생성하려면 프로젝트 루트에서 `blender -b -P tools/rider.py`를 실행합니다. 테스트는 `npm test`로 실행합니다.
- 거리와 상점은 절차적으로 생성합니다. 실시간 평면 반사와 노멀 맵으로 물기와 노면을 표현합니다. 음향과 음악은 실행 중 합성합니다.
- [데이터와 라이선스](NOTICE.txt)

## Data credits

Street spacing from Overture Maps, © OpenStreetMap contributors, [ODbL 1.0](https://www.openstreetmap.org/copyright). The source extract is included in `assets/euljiro.json`. See [NOTICE.txt](NOTICE.txt) for provenance and third-party terms.
