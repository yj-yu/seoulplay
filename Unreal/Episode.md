# 비 온 뒤의 서울 · 을지로 에피소드

[서울 전역 자유 이동 모드와 PC 빌드 안내](README.md)

[웹 게임](../README.md)과 별도로 만든 **Unreal Engine 5.6용 C++ 프로토타입**입니다. 비가 그친 뒤 충무로 사진관에서 필름을 받아 수표로의 을지로극장으로 가져가는 짧은 임무가 있습니다. 을지로 일대 교차로 간격을 참고한 가상의 12개 블록입니다.

![충무로 사진관 근처의 쿠페와 배달원. Blender Cycles 렌더](../docs/ue-cycles.jpg)

위 그림은 **Blender Cycles에서 렌더링한 제작 장면**입니다. 게임에 넘기는 거리, 간판, 쿠페, 배달원 모델을 사용했습니다. Blender에서는 HDR 하늘, 별도 조명, 안개 합성과 AgX를 사용합니다. 엔진에는 Lumen, 가상 섀도 맵, TSR, 대기와 안개, 별도의 재질 구성을 지정했습니다. 두 렌더러의 조명과 반사는 다릅니다.

## 확인한 범위

- Blender에서 FBX 48개를 다시 읽어 재질 슬롯과 UV를 검사했습니다. 쿠페 크기, 번호판 방향, 상점 폭과 원점도 검사했습니다.
- 거리 배치 3,158건과 출입 지점을 검사하고, 실제 게임에서 쓸 C++ 주행 코드를 Linux에서 독립 실행했습니다. 키 입력에 해당하는 값으로 필름 수거부터 주행, 하차와 배달, 보상까지 테스트합니다.
- 제작 환경에 Unreal Editor가 없어 **UE 모듈 빌드, 에디터 임포트, 실제 플레이와 패키징은 검증 전**입니다. 이 저장소에는 Windows 실행 파일이 없습니다. 화면 품질과 프레임 속도는 아직 알 수 없습니다.
- 이 에피소드는 단일 지역과 반복 가능한 임무 하나입니다. 보행 애니메이션은 분할 메시를 관절별로 움직이며, 충돌과 주행은 간소화한 수치 모델입니다. 행인은 배경 모델이고 버스 3대가 정해진 차선을 이동합니다. 웹판의 전체 이야기, 음향과 진행도 저장은 포함하지 않습니다.

## 에피소드 실행

Unreal Engine 5.6, Visual Studio 2022의 C++ 게임 개발 도구와 Windows SDK가 필요합니다. 목표 환경은 DX12와 Shader Model 6을 지원하는 Windows PC입니다. 상위의 `assets` 폴더에서 공용 재질을 가져오므로 저장소 전체를 사용합니다. 배포된 FBX와 이미지로 시작할 때는 Blender, Node.js, fal 키가 필요 없습니다.

저장소 루트의 PowerShell에서 다음 명령을 사용합니다.

```powershell
.\Unreal\Build.ps1 -Play -Episode
```

기본 엔진 경로는 `C:\Program Files\Epic Games\UE_5.6`입니다. 설치 위치가 다르면 `-EngineRoot "D:\Epic\UE_5.6"`을 덧붙입니다. 스크립트가 에디터 모듈을 빌드하고 Python 커맨들릿으로 재질과 메시를 `Content/Baked`에 생성합니다. 재실행하면 생성 폴더의 같은 이름 에셋을 덮어씁니다. 로그는 `Unreal/Saved/Logs/SeoulPlay.log`에 남습니다.

- `-Play`는 임포트 후 게임 창을 엽니다. 에피소드에는 명령행 옵션 `-Episode`가 필요합니다. Play 시점에 `Content/Seoul/City.json`을 읽어 거리를 생성합니다.
- `-Package`는 임포트 후 Windows Development 패키징을 시도합니다. 출력 위치는 `Unreal/Saved/WindowsBuild`입니다.
- 먼저 사진관 앞에서 상호작용할 수 있는지, 간판이 좌우로 뒤집히지 않았는지, 전조등과 노면 반사가 보이는지 확인합니다. 패키지에서도 동일한 거리와 조명이 나타나는지, 코너에서 카메라가 끊기지 않는지 확인해야 합니다.

## 조작과 첫 임무

| 입력 | 기능 |
| --- | --- |
| WASD, 마우스 | 걷기와 시선 이동, 운전 중 가감속과 조향 |
| F | 필름 수령, 승하차, 필름 전달 |
| 왼쪽 Shift | 달리기, 가속 중 부스트 |
| Space | 제동 |
| C, H | 시점 전환, HUD 표시 전환 |
| R | 캐릭터와 차를 출발점으로 복귀시키고 현재 배달 초기화 |

연두색 목표를 따라 사진관 앞에서 F를 누르고 파란 쿠페로 돌아옵니다. 차에 타면 시간이 흐릅니다. 을지로3가 교차로에서 좌회전해 서쪽으로 달린 뒤 수표로에서 남쪽으로 꺾습니다. 극장 앞에 정차하고 F로 내려 극장 앞에서 다시 F를 누르면 35,000원을 받습니다. HUD 안내 문구는 영어입니다.

![충무로 사진관 앞의 쿠페. Blender Cycles 렌더](../docs/ue-front.jpg)

## 주행 장면

C++에서 기록한 경로를 따라가는 Blender 카메라의 202, 351, 905번째 프레임입니다. 좌회전, 을지로 직선 구간과 수표로 진입을 보여줍니다.

![Blender 주행 구도 세 장](../docs/ue-chase.jpg)

## 제작 파일과 테스트

아래 명령은 `Unreal` 디렉터리 기준입니다. Linux의 Python 3, g++과 Blender 4.3에서 검사했습니다.

```sh
python3 Tests/check.py --replay
blender -b -t 2 --python-exit-code 1 -P Tests/roundtrip.py
```

`--replay`는 운전 구간을 60Hz로 기록한 `Tools/_work/chase.csv`를 추가합니다. 출발과 정차 사이의 차량 위치, 조향, 바퀴 회전과 버스 좌표가 들어갑니다.

원본 장면을 재생성하려면 먼저 저장소 루트에서 `npm ci`를 실행한 뒤 `Unreal`에서 다음 명령을 사용합니다. `export`는 저장소의 FBX, 재질 목록과 도시 데이터를 다시 만듭니다.

```sh
node Tools/geometry.mjs
blender -b -t 4 --python-exit-code 1 -P Tools/seoul.py -- export
blender -b -t 4 --python-exit-code 1 -P Tools/seoul.py -- render final save
blender -b -t 4 --python-exit-code 1 -P Tools/seoul.py -- render reverse final
blender -b -t 4 --python-exit-code 1 -P Tools/chase.py
blender -b -t 4 --python-exit-code 1 -P Tests/replay.py
```

- FBX는 Blender 4.3에서 만들었습니다. 최종 렌더와 애니메이션은 CPU 노이즈 제거를 지원하는 `bpy` 5.3.1에서 실행했습니다. 해당 환경에서는 `python3 Tools/seoul.py render final save`처럼 호출할 수도 있습니다. 노이즈 제거 기능이 없는 빌드에서는 렌더 명령에 `no-denoise`를 추가합니다.
- `Tools/_work`에 정방향과 반대편 PNG, 텍스처를 포함한 `AfterRain.blend`가 생깁니다. `Tools/chase.py`는 이 장면과 앞서 기록한 CSV로 30fps의 편집 가능한 주행 장면 `SeoulPlay-Chase.blend`를 만듭니다. 카메라는 추적 구도용으로 별도 연출했습니다. 이 파일의 30fps는 타임라인 설정입니다.
- 간판과 포스터는 직접 조판한 PNG입니다. 수정할 때만 Pillow와 Noto Sans CJK Bold를 준비해 `python3 Tools/atlas.py`를 실행합니다. 환경 변수 `SEOUL_FONT`와 `SEOUL_FONT_INDEX`로 글꼴과 인덱스를 지정할 수 있습니다.
- `Tools/poster.py`는 선택 사항입니다. 기본 실행은 프롬프트만 출력합니다. `--apply`는 지정한 로컬 이미지를 포스터에 씁니다. `--generate-paid`와 환경 변수 `FAL_KEY`를 함께 제공하는 경우에만 fal에 유료 요청을 보냅니다. 기본 장면 제작에는 사용하지 않았습니다.

도로 간격은 Overture Maps와 © OpenStreetMap contributors 자료를 바탕으로 했습니다. [출처, ODbL 및 공용 텍스처 라이선스](../NOTICE.txt)를 참조하세요.
