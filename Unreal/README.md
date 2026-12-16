# SeoulPlay 2035 · 서울 자유 이동

**Windows PC용 Unreal Engine 5.6 소스 프로젝트입니다.** 강남역에서 시작해 25개 구를 둘러봅니다. T로 맑은 낮, 노을, 비, 심야를 전환합니다. M을 누르면 현재 위치와 이동할 구를 표시합니다.

2035년 서울의 건물 외장과 옥상 설비, 스카이라인 서킷을 생성하는 C++ 코드를 공유합니다. 이 변경은 UE 5.6 에디터에서 아직 검증하지 않았습니다. 두리와 연우의 거리 의뢰와 기록 대조는 [PC 독립 실행판](Desktop/README.md)에 구현했습니다.

### 건축 조명

`Build.ps1 -Play`로 `M_Metro_Solid`와 `M_Metro_Office`를 다시 가져오면 낮과 밤의 전환에 맞춰 주요 건축물에 조명이 켜집니다. `MetroStream.h`는 지도에 포함된 주요 건물의 정점 색상 알파에 조명 구분값을 전달합니다. `Tools/metro_materials.py`가 `Desktop/shaders/facade.glsl`의 수식을 HLSL로 변환합니다. 머티리얼 재생성과 실제 광량은 UE 에디터에서 확인해야 합니다.

### 성문과 외장재

`PalaceGate.h`는 광화문과 숭례문, 흥인지문의 가까운 구역을 읽을 때 현판, 홍예석, 공포와 서까래를 생성합니다. PC 독립 실행판의 먼 거리 렌더링에는 기존 실루엣을 사용합니다. 석축 아래의 보행과 카메라 판정에는 문기둥과 옹성의 바닥 윤곽을 사용합니다.

`M_Metro_Solid`를 다시 가져오면 `Desktop/shaders/masonry.glsl`의 석재, 벽돌, 기와와 단청 무늬를 HLSL로 변환합니다. 116~117의 U 좌표는 직접 깎은 부재를 벽돌 줄눈과 구분합니다. 에디터에서 법선 방향과 실제 색을 추가로 확인해야 합니다.

`M_Metro_Ground`는 `Desktop/shaders/park.glsl`에서 공원 식생과 숭례문 돌길을 가져옵니다. 문 아래 문턱은 두 성문의 보행 지형에 맞춰 제거했습니다. 숭례문 남쪽 길은 기존 건물 모서리를 돌아 동쪽으로 휘어집니다. 머티리얼을 다시 가져온 다음 문 아래에서 돌길이 끊기지 않고 이어지는지 확인하세요.

### 잠실의 유리 돛과 빛의 회랑

`Spire.h`는 잠실의 근접 타일에서 외벽 96면과 130개 층의 유리, 돌출 마감재와 꼭대기의 두 날개를 만듭니다. 지면에는 네 개의 곡면 로비와 세 겹의 펜던트를 달고, 그 사이 통로를 열었습니다. 로비 외곽선과 보행 판정은 같은 꼭짓점을 사용합니다. PC 독립 실행판에서 먼 곳은 기존 경량 모델로 표시합니다.

두 빌드 모두 `M_Metro_Solid`에 해당하는 면의 U 좌표 120~126을 외장재 구분에 사용합니다. UE에서는 금속과 유도등을 적용하려면 머티리얼을 다시 가져오세요. PC 독립 실행판은 항공 촬영 시 카메라 위치에서 주변 반사를 갱신하고 먼 거리에서 서울 지도를 이용해 강과 도로를 유리에 비춥니다. UE의 반사와 조명은 에디터 확인이 필요합니다.

### GT 차량

`Art/Meshes/CoupeGT.fbx`와 `WheelGT.fbx`는 차체 원점, 타이어 반경과 도장 슬롯을 기존 차량과 공유합니다. UE에서는 `Build.ps1 -Play`로 두 메시와 머티리얼을 가져옵니다. 기존 프로젝트에 둘 중 하나가 없으면 플레이어 차도 기존 모델로 표시됩니다. PC 독립 실행판에서는 58m 안의 플레이어와 라이벌만 정밀 모델을 사용합니다. 주변 교통 차량은 기존 모델을 씁니다.

기본 차량 FBX를 교체했거나 `Tools/export_assets.py`로 팔레트를 다시 만든 뒤에는 아래 순서로 정밀 차체와 휠을 재생성합니다. Blender 4.3에서 실행합니다.

```sh
blender -b -t 4 --python-exit-code 1 -P Tools/grand_tour.py
blender -b -t 4 --python-exit-code 1 -P Tests/roundtrip.py
```

### 강남역 광장과 심야 국수

시간의 방 지붕과 안내판, 출구 표지, 식당 설비와 식기는 두 프로젝트가 같은 C++ 형상 데이터를 사용합니다. `Build.ps1 -Play`로 임포트를 다시 실행해 `Art/Pavilion.png`와 `Art/Diner.png`에 대응하는 `M_Metro_Pavilion`, `M_Metro_Diner`를 생성하세요. 기존 임포트만 사용하면 새 간판이 빠질 수 있습니다.

[독립 실행판의 식사](Desktop/README.md#두-그릇)에는 주민 초대와 대화, 조리, 결제가 포함됩니다. UE 소스의 식당에는 완성된 국수를 배치합니다. 실시간 조리 연출과 식당 소리, 광장의 베이크 조명은 독립 실행판 전용입니다.

![남산서울타워와 도심](../docs/metro-namsan-0.jpg)

이 문서의 이미지는 게임과 같은 C++ 지형 생성기와 메시 데이터를 별도 OpenGL 도구로 렌더링했습니다. 라이팅과 후처리는 도구별로 다릅니다. 제작 환경에 UE 에디터가 없어 Unreal 모듈 컴파일, 재질 임포트, 화면, 조작, 성능 및 패키징은 아직 검증하지 못했습니다. 독립 실행판 빌드와 게임 화면은 [City Sprint](Desktop/README.md)에 정리했습니다.

## Windows에서 실행

저장소 전체, UE 5.6, Visual Studio 2022의 C++ 게임 개발 도구, Windows SDK, DX12와 Shader Model 6을 지원하는 GPU가 필요합니다. 지도와 FBX가 들어 있어서 원본 서울월드 저장소, API 키나 Blender 없이 빌드할 수 있습니다. 저장소 루트에서 PowerShell로 실행합니다.

```powershell
.\Unreal\Build.ps1 -Play
```

- 기본 엔진 경로는 `C:\Program Files\Epic Games\UE_5.6`입니다. 다른 설치 경로는 `-EngineRoot "D:\Epic\UE_5.6"`으로 지정합니다.
- 스크립트는 빌드 전에 지도 팩 SHA-256을 검사합니다. 에디터 모듈을 빌드하고 Python 커맨들릿으로 재질과 메시를 `Content/Baked`에 생성합니다. 이 폴더 안의 같은 이름 에셋은 재생성됩니다. 로그는 `Saved/Logs/SeoulPlay.log`에 있습니다.
- 에디터의 Entry 맵은 비어 있습니다. 지형은 Play 시점에 생성합니다. `-Package`는 Windows Development 패키징을 시도합니다. 출력 위치는 `Saved/WindowsBuild`입니다.
- `-Play -Episode`로 [기존 을지로 필름 배달](Episode.md)을 엽니다. 패키지에서는 실행 파일에 `-Episode`를 전달합니다. 에피소드의 직선화된 거리와 서울 모드의 실제 도로 좌표는 별도입니다.

## 서울 모드의 인물

PC의 서울 모드에 [얼굴과 의상 데이터](Art/Cast/README.md)를 연결했습니다. 강남역의 소라와 재호, 25개 구의 주민과 보행자를 플레이어 주변 55m 안에서 최대 18명까지 표시합니다. 플레이어도 이 수에 포함됩니다. 6m 안으로 다가가면 얼굴과 옷의 세부 묘사를 높이고 8m 밖으로 멀어지면 가벼운 모델로 바꿉니다. 1인칭으로 전환하거나 차에 타면 플레이어의 보행 모델을 숨깁니다.

`Build.ps1 -Play`가 네 장의 텍스처로 피부, 눈, 머리카락과 의상 등 8종의 재질을 만듭니다. iOS와 을지로 에피소드는 기존 모델을 사용합니다. UE 쪽에는 인물 표시와 동작을 연결했습니다. 주민 대화와 선택에 따른 결과는 현재 독립 실행판에서 플레이할 수 있습니다.

## 조작

| 키 | 동작 |
| --- | --- |
| B, Enter | 서울 25개 구 사건 기록 열기, 현재 위치에서 다음 현장까지 길 안내. 장 종료 시 1은 보도, 2는 증인 보호 |
| 사건 기록에서 Space | 조사 출발지로 빠른 이동 |
| Z 또는 게임패드 RB | 레이스에서 최대 4초 되감기, 다시 누르면 그 지점에서 재개. 경기당 2회 |
| F5 | 강남 스카이라인 고가 서킷 두 바퀴 |
| F1~F4 | 한남대교, 강남, 여의도, 광화문에서 라이벌과 경주 |
| G, 좌우 방향키, Enter | 차고 열기, 색상 선택, 구입 또는 적용. G로 닫기 |
| P, N | 보유한 차 색상 순환, 음소거 |
| J | 스프린트 시작 또는 재도전, 완주 후 다음 코스 |
| K | 현재 출발지의 필름 배달 시작 또는 취소, 목적지에서 하차 후 F로 전달 |
| WASD, 마우스 | 운전, 보행, 시선 조절 |
| F | 차 가까이에서 탑승, 감속 후 하차 |
| 왼쪽 Shift, Space | 부스트 또는 달리기, 차량 제동 |
| M | 서울 지도. 구를 클릭하거나 방향키로 고른 다음 Enter로 이동. M으로 취소 |
| 1~9 | 광화문, 을지로3가, 한남대교, 강남, 여의도, 홍대, 잠실, 성수, 동대문 |
| V, Q, E | 항공 카메라 전환, 하강, 상승. 다시 V를 누르면 캐릭터로 복귀 |
| T | 맑은 낮, 노을, 비, 심야 순으로 전환 |
| C, H, R | 시점 전환, HUD 표시 전환, 마지막 선택 지역 재시작 |

![한강과 한남대교](../docs/metro-water-0.jpg)

## 축척과 데이터

서울월드의 시청 부근 원점(37.5665° N, 126.978° E)과 미터 좌표를 유지했습니다. 원본의 동쪽 x와 남쪽 z를 UE의 북쪽 X와 동쪽 Y로 변환합니다. 높이는 Z입니다. 1m를 UE 100cm로 배치합니다. 원본의 고정 위경도 환산 계수를 사용하므로 지역에 따라 실제 측지 거리와 약간 다릅니다.

- 서울 25개 구에서 원본 지물 타일 2,622개와 1km 지형 타일 869개를 사용합니다. 지형은 10m 표본 간격입니다. 주변부를 포함하는 500m 셀 3,476개를 68개 파일에 담습니다. 이 셀의 합계 면적은 행정구역 면적과 다릅니다.
- 일반 건물 659,557개 중 90,379개에 원본 높이 추정 표시가 있습니다. 표시가 없는 건물도 층수 환산 등 오차가 가능합니다. 타일과 원본 건물 번호를 남겨 개별 교체가 가능합니다.
- 지형이 없는 원본 타일 2개와 삼각형을 구성할 수 없는 외곽선 966개를 제외했습니다. 색인과 건수가 다른 2개 타일은 실제 레코드를 따릅니다. [변환 내역](Content/Seoul/Metro/index.json)에 사유와 ID가 있습니다.
- 차도와 보행로 등을 합한 원본 선형 레코드는 193,113개입니다. 중복 구간을 포함할 수 있습니다. 한강 교량 27개 프로필 중 서울 지형 범위에서 도로 상판으로 생성한 것은 22곳입니다. 전용 철교 4곳은 분리하고 지형 밖 팔당대교는 주행 대상에서 제외했습니다. 상판 높이, 램프와 교각은 추정입니다.
- [랜드마크 41개](Content/Seoul/Metro/landmarks.json)는 원본 생성기로 만들어 별도 파일에 배치했습니다. 왕십리역은 지형 표본에서 높이를 가져옵니다. 일반 외벽, 지붕 시설, 차선과 수목 위치는 절차적으로 표현했습니다. 수종은 서울시 가로수 격자, 산림은 토지 피복을 참고했습니다.
- [출처 및 라이선스](Content/Seoul/Attribution.txt)에 KoreaWorld RPG, © OpenStreetMap contributors, Overture Maps, 국토교통부, 행정안전부, 서울시, ESA 등 원자료를 정리했습니다. 변환된 지리 데이터베이스는 ODbL 1.0으로 제공합니다.

## 도로 재설계

일반 도로 중 반폭이 2.9m 이상이고 폭 보정이 한쪽당 65cm 이내인 구간은 차로당 3.55m로 재구성합니다. 이 폭을 포장, 차선, 교통 차량, 주행 판정과 길찾기에 함께 사용합니다. 고가도로와 교량 연결로는 기존 접속 폭을 유지합니다. 분리된 편도 4차로 이상 대로에서 교통 버스는 중앙의 파란 이중선 안쪽을 이용합니다. 플레이어에게 차로 이용 벌점은 없습니다.

교차로 중심의 월드 좌표에 따라 신호 주기를 엇갈리게 배치합니다. 한 축의 녹색 13.5초와 황색 3초가 끝나면 1.5초 동안 두 축이 모두 적색입니다. 교통 AI와 두 렌더러가 같은 신호 시차를 사용합니다. 신호 재질을 갱신하려면 UE 프로젝트 에셋을 다시 임포트하세요.

- [도로 생성기](Tools/roadworks.py)는 원본 타일에서 교차로 후보 2,668개를 1,631개로 묶고 고가도로의 경사를 조정합니다. 교량 상판과 겹치는 4,950개 구간을 제외하고 63,825개 구간의 높이를 다시 계산합니다. 결과는 `roadwork.bin`에 저장합니다. 지형의 높이도 고가도로 아래에서 보정합니다.
- [도로 메시](Source/SeoulPlay/Roads.inl)는 강남역 사거리의 기존 진입점 여덟 곳을 네 개 차도로 잇습니다. 한강은 반포 상하부를 포함한 상판 23개의 양끝에 진입·진출로 86개와 회차로 세 곳을 만듭니다. 연결로 인근 건물 열 동을 이동하거나 축소했습니다. 차선과 연결로, 회차로는 게임을 위해 설계했습니다.
- 차량과 보행자는 이전 프레임의 높이를 기준으로 도로 층을 고릅니다. 주요 교차로의 적색·황색·녹색 신호와 교통 차량은 같은 36초 주기를 사용합니다. 급경사 50개 구간은 양끝의 기존 높이를 유지하기 위해 기본 경사 목표를 넘습니다.

## 길 안내

`Tools/network.cpp`는 주행에 쓰는 차도와 건물 외곽선에서 도로망을 만듭니다. 높이가 다른 교차로, 차폭과 경사, 타일 경계를 고려하고 강남에서 왕복할 수 있는 311,865개 지점을 `navigation.bin`에 저장합니다. `Navigation.h`에서 차량의 높이와 진행 방향을 반영해 A*로 경로를 찾습니다. 서울 지도와 도로 타일은 독립적으로 불러옵니다. `M`에서 남은 경로를 볼 수 있습니다. 실제 교통 상황과 모든 회전 제한은 반영하지 않습니다.

`Tests/navigation.cpp`는 강남역에서 첫 현장으로 가는 구간과 각 조사 종료 지점에서 다음 구로 가는 길을 순서대로 검사합니다. 약 172km의 경로에서 0.9m 이내 간격으로 높이 변화와 차량 충돌을 확인합니다. 움직이는 교통을 넣은 완주 테스트는 별도입니다. 주민 대화, 우산, 보행자 의뢰와 자유 목적지 지정은 현재 독립 실행판 기능입니다.

## 엔진 구성과 한계

`Metro.h`에서 지형과 거리 메시, 건물 외곽 충돌 및 주행 표면을 만듭니다. `MetroStream.h`는 시작 지점의 3×3 셀을 먼저 생성합니다. 주변 최대 9×9 셀까지 백그라운드 작업 3개로 읽고, 게임 스레드에서 프레임마다 최대 한 셀을 추가합니다. 범위를 벗어난 지형은 내립니다. 이동 중 로딩 속도와 프레임 지연은 실제 PC에서 측정해야 합니다.

UE에서는 Procedural Mesh Component, 동적 하늘, 방향광, 안개와 노면 거칠기 변화를 사용합니다. 비는 화면에 그리는 빗줄기 효과입니다. 주변 차량은 도로 연결, 신호와 앞차에 반응합니다. 34개 필름 배달과 4개 주행 코스의 판정은 독립 실행판과 공유합니다. UE 소스에는 도색과 보상, 엔진음, 한글 간판과 수목, 가로등과 창문 조명을 연결했습니다. `SeoulPlay-v1` 슬롯에 기록, 잔액, 지역, 도색, 날씨를 저장하도록 작성했습니다. 물리 게임패드, 한글 미니맵과 고스트 파일 저장은 독립 실행판에서 지원합니다. 실내, 모든 건물의 정밀 외벽, 랜드마크별 충돌, 모든 교통 규칙과 입체 교차로의 구현은 완성 전입니다. 고가 아래로 진입하면 높이가 바뀌거나 일부 경사로에서 도로가 지면과 겹칠 수 있습니다. 실제 길 안내에는 사용할 수 없습니다.

![해 질 무렵의 잠실](../docs/metro-jamsil-1.jpg)

## 엔진 밖 테스트

`Unreal` 디렉터리에서 Python 3 및 g++로 실행합니다.

```sh
python3 Tests/metro_check.py --sanitize
python3 Tests/check.py
```

지도 팩과 랜드마크를 전부 읽고 메시 인덱스와 유한 좌표, 타일 경계 6,798개의 높이 및 토지 피복을 확인합니다. 25개 구의 기준점과 9개 빠른 이동 지점에서 도로 선택, 출발, 제동, 하차, 재탑승을 검사합니다. 같은 주행 코드로 한남대교 상판 중앙 610m를 주행합니다. 네 코스의 출발 대기, 주변 차량 이동, 교통을 비운 후 완주 판정, 34개 배달의 시작점, 경유 지점, 하차와 보상 처리도 검사합니다. 새 연결로와 회차로 889개 구간의 중앙 및 차선별 주행 위치를 40cm 이하 간격으로 검사합니다. 건물 충돌과 지형 간섭, 교량 양끝 46곳의 경로 연결을 확인합니다. 서울 전역 모든 도로가 이어진다는 보증은 아닙니다.

OpenGL 검사용 이미지에는 ModernGL, NumPy, Pillow, EGL이 필요합니다. 다음은 남산 구도를 만드는 예입니다.

```sh
g++ -std=c++20 -O2 -I Source/SeoulPlay Tests/dump.cpp -o /tmp/metro-dump
/tmp/metro-dump 0 1 5 /tmp/civic.bin
python3 Tests/preview.py /tmp/civic.bin namsan 0 /tmp/namsan.jpg 1920
```

## 원본 데이터로 재생성

제작자용 절차입니다. 원본 저장소는 [9ddefa08](https://github.com/yj-yu/koreaworld-rpg/tree/9ddefa089653f4688212ea89f2d37bea2f646f27)로 고정합니다. Node.js 22 이상, g++ 14, Python 3.10 이상, NumPy, Pillow, Noto Sans CJK Bold가 필요합니다. 글꼴은 `SEOUL_FONT`와 `SEOUL_FONT_INDEX`로 바꿀 수 있습니다. 저장소 루트에서 `npm ci`를 실행한 뒤 `Unreal`로 이동합니다. 다음 명령은 지도 팩과 텍스처를 다시 씁니다.

```sh
git clone --filter=blob:none --no-checkout https://github.com/yj-yu/koreaworld-rpg.git /tmp/seoul-source
git -C /tmp/seoul-source sparse-checkout set --no-cone '/public/chunks/c_*.bin' '/public/chunks/height_*.bin' '/public/chunks/manifest.json' '/public/data/han-river.json' '/public/data/seoul-street-trees.bin' '/public/data/landmarks-meta.json' '/public/data/world-static.json' '/src/chunk-decode.js' '/src/han-geo.js' '/src/landmarks/' '/src/districts.js' '/package.json'
git -C /tmp/seoul-source checkout --detach 9ddefa089653f4688212ea89f2d37bea2f646f27
node Tools/bake_metro.mjs /tmp/seoul-source
python3 Tools/roadworks.py
g++ -std=c++20 -O3 -ISource/SeoulPlay Tools/contracts.cpp -o /tmp/contracts
/tmp/contracts > /tmp/routes.inl && cp /tmp/routes.inl Source/SeoulPlay/ContractRoutes.inl
g++ -std=c++20 -O3 -ISource/SeoulPlay Tools/network.cpp -o /tmp/network
/tmp/network Content/Seoul/Metro/navigation.bin
node Tools/landmarks.mjs /tmp/seoul-source
python3 Tools/atlas_metro.py /tmp/seoul-source
python3 Tools/facades.py
python3 Tests/metro_check.py
```
