# SeoulPlay 2035 · PC 알파 12

![야간 쉼터 앞에서 소라와 대화](../../docs/pc-shelter.jpg)

Windows x64와 Linux x86-64용 싱글 플레이 알파입니다. 위 화면은 Windows 실행 파일의 대화 장면을 Wine과 소프트웨어 OpenGL에서 캡처했습니다. 이 버전은 SDL2와 OpenGL 3.3을 사용합니다. [Unreal Engine 프로젝트](../README.md)와 지형, 건물, 도로, 교통, 주행, 배달, 스프린트 판정 코드를 공유합니다.

## 플레이

ZIP 전체를 풀고 Windows에서는 `SeoulPlay.exe`, Linux에서는 `./SeoulPlay`를 실행합니다. 그래픽 드라이버가 OpenGL 3.3을 지원해야 합니다. 인터넷이나 별도 게임 계정은 필요 없습니다. 배포본은 서명하지 않았습니다.

처음에는 강남역 광장에 서 있습니다. **한 자리의 밤**은 처음부터 끝까지 걸어서 진행할 수 있습니다. `WASD`로 이동하고 `E`로 소라와 대화한 뒤 `Enter`로 수락하세요. 마루 03과 재호를 만나고, 원한다면 쉼터 안의 장부도 조사하세요. 소라에게 돌아와 결정한 뒤 당사자를 다시 찾아가면 결과를 듣고 사례비를 받습니다. 대화에서 확정한 진행 상황과 선택은 저장됩니다.

`4`는 광장으로 돌아가기, `F`는 주차된 차 옆에서 승하차, `R`은 현재 지역의 차량 출발점으로 이동입니다. `ESC` 메뉴에서 기록과 조작법을 볼 수 있습니다. [전체 조작법](PLAY.txt)에는 게임패드 배치도 있습니다.

- `B`로 사건 기록을 열고 `Enter`로 다음 구의 첫 현장까지 직접 운전합니다. 하늘색 경로에서 벗어나면 다시 길을 찾습니다. 조사 구간에 도착하면 주황색으로 바뀝니다. 사건 기록의 `Space`로 조사 출발지까지 빠른 이동도 가능합니다. 구마다 두 곳에서 통과, 저속 촬영 또는 정차 녹음을 마치고 제보자에게 걸어가 `F`로 증언을 받습니다. 장마다 `1`로 보도, `2`로 증인 보호를 선택합니다.
- **서울의 목소리**에서 서울 25개 구의 주민 기록을 모읍니다. `M`을 열고 방향키나 왼쪽 번호로 구를 선택한 뒤 `Enter`로 안내를 시작하세요. 미수집 지점은 직선거리 300m 이상 떨어져 출발해 하늘색 원 안에 정차해야 합니다. 처음 수집한 구마다 3,000원, 모두 완성하면 25,000원을 추가로 받습니다. `Space`로 빠른 이동하면 기록이 열리지 않습니다. 게임패드에서는 View로 지도, 방향키로 선택, X로 기록 지점 안내, Y로 취소, A로 빠른 이동, B로 닫기입니다.
- `M` 지도에서 우클릭하면 가까운 주행 가능 도로로 안내합니다. 자유 주행 중 지도에서 `Backspace`로 경로를 지울 수 있습니다. 왼쪽 클릭은 해당 구로 바로 이동합니다.
- `F`로 내려 하늘색 또는 연두색 점이 있는 곳까지 걸어가 `E`로 주민과 대화합니다. 여덟 종류의 의뢰가 있습니다. 연두색은 아직 기록이 없는 두리와 연우입니다. 두 의뢰와 F5 완주 기록을 모으면 B 화면에 단서가 열립니다. `Enter`로 수락하고 미니맵의 `P` 지점에 주차된 차에 타면 시간이 흐릅니다. 목적지에서 정차하면 사례비를 받습니다. 큰 충돌 없이 도착하면 5,000원을 추가로 받습니다.
- `K`로 지역별 필름 배달을 시작합니다. 주황색 선은 추천 경로입니다. 목적지에서 내려 주황색 표시로 걸어간 다음 `F`로 전달합니다.
- `J` 또는 `F1~F5`로 주황색 라이벌과 경주합니다. 시속 58km 이상으로 게이트 중앙을 공략하면 부스트를 회복합니다. 연두색 게이트를 통과하면 개인 최고 기록과 시간 차이가 나옵니다. 최고 기록의 차량은 충돌하지 않습니다.
- 레이스 도중 `Z` 또는 게임패드 `RB`로 최대 4초를 되감습니다. 다시 눌러 복귀 지점을 고릅니다. 경기당 두 번까지 가능하며 사용하면 해당 경기의 골드와 개인 기록 갱신은 제외됩니다.
- `G`로 차고에서 배달 수입과 레이스 상금을 써서 차체 색상을 구매합니다. `P`는 보유 색을 바꿉니다.
- `T`는 맑은 낮, 노을, 비, 심야를 순환합니다. `V`를 누르면 자유 비행을 시작합니다.

![강남역 필름 배달](../../docs/pc-courier.jpg)

## 소스에서 빌드

빌드 스크립트는 Debian 13 x86-64에서 사용했습니다. Blender 4.3, Python 3와 Pillow, g++ 14, fonts-noto-cjk, fonts-dejavu-core, SDL2와 libGL이 필요합니다. Windows 빌드는 추가로 Zig 0.14.1의 C++ 도구 모음을 사용합니다. 원본 FBX와 지도 데이터는 저장소에 있습니다. 아래 명령은 저장소 루트에서 실행합니다.

```bash
mkdir -p /tmp/seoul-sdk
curl -fL https://www.libsdl.org/release/SDL2-devel-2.32.10-mingw.tar.gz -o /tmp/seoul-sdk/sdl.tar.gz
echo '83a5d74012311edc3c0d40ea6faecbe57ad692aa033fa5dc273cc937e3938ff2  /tmp/seoul-sdk/sdl.tar.gz' | sha256sum -c -
tar xf /tmp/seoul-sdk/sdl.tar.gz -C /tmp/seoul-sdk
export SDL_SDK=/tmp/seoul-sdk/SDL2-2.32.10
export ZIG_HOME=/path/to/zig-0.14.1
cd Unreal
Desktop/build.sh windows
Desktop/build.sh linux
```

결과는 `Unreal/Desktop/build/`의 ZIP 두 개입니다. 산출물 디렉터리를 지정할 때는 두 번째 인자로 절대 경로를 넣습니다. 빌드 스크립트가 Blender에서 FBX의 메쉬, 법선과 재질을 변환하고 한글 글꼴, 가로수, 가상의 간판을 생성합니다. 라이선스와 [지리 정보 출처](../Content/Seoul/Attribution.txt)는 배포본에 동봉합니다. 지도 데이터와 원본 라이선스를 유지하세요.

## 개발용 확인

`Unreal/`에서 실행합니다. 마지막 명령은 SDL 창에 표시할 장면을 PPM과 48 kHz 스테레오 실수 PCM으로 내보냅니다. 캡처 인자는 폴더, 출발지 번호, 날씨 번호, 프레임 수, 가로 해상도와 모드 순서입니다. 여러 장을 출력할 때 게임 시간을 초당 20장으로 고정합니다. 프레임 수는 실시간 성능 지표로 쓸 수 없습니다.

```bash
python3 Tests/check.py
python3 Tests/metro_check.py --sanitize
python3 Tests/desktop_test.py
g++ -std=c++20 -O3 -ISource/SeoulPlay Tools/contracts.cpp -o /tmp/contracts
/tmp/contracts > /tmp/routes.inl && cmp /tmp/routes.inl Source/SeoulPlay/ContractRoutes.inl
g++ -std=c++20 -O3 -ISource/SeoulPlay Tools/network.cpp -o /tmp/network
/tmp/network /tmp/nav.bin && cmp /tmp/nav.bin Content/Seoul/Metro/navigation.bin
# 마지막 인자는 녹화 전에 진행할 프레임 수입니다. 초당 20프레임입니다.
SDL_VIDEODRIVER=offscreen Desktop/build/SeoulPlay --capture /tmp/skyline 4 3 180 1280 race 75
SDL_VIDEODRIVER=offscreen Desktop/build/SeoulPlay --capture /tmp/drive 0 1 150 1280 race
```

`board`는 사건 기록을 열고 `route`와 `routeMap`은 직접 주행과 그 경로를 표시합니다. `story`는 빠른 이동으로 첫 조사를 시작합니다. `street`과 `talk`는 보행자와 대화 화면 확인용으로, 강남역인 3번에서 사용할 수 있습니다. `race`는 0~3번 코스를 고릅니다. `drive`, `walk`, `flight`, `courier`, `orbit`, `pause`, `garage`, `slide`, `boost`, `map` 모드는 0~33번 출발 지점을 사용합니다. 날씨는 0부터 차례로 맑음, 노을, 비, 심야입니다.

## 범위

서울 25개 구의 지형과 도로를 바탕으로 만든 게임입니다. 차선·신호 체계, 상점, 건물 외관과 식생에는 절차적 표현이 들어갑니다. 주변 차량은 최대 32대까지 생성합니다. 이들은 도로를 따라 이동하며 앞차와 주요 교차로 신호에 반응합니다. 강남대로와 테헤란로가 만나는 사거리는 새로 설계했습니다. 한강 교량 22곳의 상·하부 차도 끝 46곳 중 43곳은 주변 차도와 연결했고, 세 곳은 게임용 회차로입니다. 연결로 주변 건물 열 동의 외곽선을 수정했습니다.

차체와 유리의 반사는 차량 주위의 여섯 방향을 순서대로 갱신합니다. 심야에는 창문과 가로등이 켜집니다. 급제동하면 노면에 타이어 자국이 남고 빗길에서는 물보라가 일어납니다. 젖은 도로와 한강에는 화면에 보이는 건물과 차량이 반사됩니다. 화면 밖의 물체는 반사에서 빠질 수 있습니다. 주변에 최대 48명의 주민이 생성됩니다. 건물과 도로를 피해 짧은 보행 구간을 걷고 비가 오면 우산을 듭니다. 건물 내부, 보행자와의 물리 충돌, 모든 입체 교차로와 실제 교통 규칙은 구현 전입니다. 일부 구간에서 자동차가 멈추거나 노면과 높이가 어긋날 수 있습니다. `R`로 마지막 출발지에 돌아갈 수 있습니다.

Linux에서 실행하고 Windows 배포본은 Wine의 가상 디스플레이에서 고정 입력으로 주행을 확인했습니다. 실물 Windows PC의 GPU별 성능과 물리 게임패드 동작은 검증 전입니다.
