# GGE (GuidGridEditor)

[English](README.md) | [한국어](README_ko.md)

## 개요

![0](docs/img/main_2.png)

GGE는 Unity 2D 프로젝트의 그리드 맵을 Unity 밖에서 그리는 독립 실행형 에디터입니다.

Unity에서 프로젝트의 스프라이트와 프리팹 목록을 내보낸 뒤, GGE에서 칸 단위로 칠해 맵을 만듭니다.

저장한 파일을 Unity가 가져오면 같은 에셋을 찾아, 그린 그대로 배치된 프리팹을 만들어 줍니다.

**GGE는 에셋을 경로가 아닌 Unity GUID로 기록합니다.** Unity에서 에셋의 이름이나 경로를 바꿔도 맵에 영향을 주지 않습니다.

## 요구 사항
- Windows 10 / 11 (x64)
- Linux (x64) (Ubuntu 26.04 에서 확인)
- OpenGL 3.3 을 지원하는 그래픽 드라이버
- Unity 6000.3 이상 + GridMap for GGE 패키지 0.2.0

## 사용 흐름
```
Unity  Tools/GridMap/Export Catalog -> <프로젝트>/GridMapCache/catalog.json(에셋 GUID 목록) + thumbs/

GGE    카탈로그를 읽어 맵을 편집        -> Assets/.../*.gridmap 저장 (셀 위치와 에셋 GUID)

Unity  .gridmap 가져오기             -> *_Generated/*_Tiles.prefab, *_Objects.prefab
```


## 설치

- Unity 프로젝트 안에서 [Unity 패키지](https://github.com/jgh-Lobee/GGE_Package)를 별도로 설치해야 합니다.

### Windows

1. [Release](https://github.com/jgh-Lobee/GGE-GuidGridEditor/releases)에서 GGE-0.3.0-win64.zip 을 받아 압축을 풀어줍니다.

2. GGE.exe 를 실행합니다.


### Linux
- 소스 빌드로 설치합니다.

- **요구 사항**
    - C++20 컴파일러, CMake 3.25 이상, Ninja, Git, pkg-config
    - [vcpkg](https://github.com/microsoft/vcpkg) (`VCPKG_ROOT` 환경 변수 설정)
    - Autotools (autoconf, autoconf-archive, automake, libtool), Python 3 (venv 포함)
    - 개발 패키지: X11, Xext, Xft, Wayland, xkbcommon, EGL, IBus
    - Noto Sans CJK 또는 나눔 고딕 (한글 표시용)

- **빌드 (각자의 사항에 맞춰 수정해 사용할 수 있습니다)**
    ```
    cmake --preset linux
    cmake --build --preset linux-release
    ./build/linux/Release/GGE
    ```

## 사용 방법
1. [Unity 패키지](https://github.com/jgh-Lobee/GGE_Package) 링크에 들어간 후 안내에 따라 패키지를 설치합니다.

2. Unity 에디터 메뉴바에서 Tools/GridMap/Export Catalog를 누릅니다.

    잠시 후 카탈로그가 저장되며 자동으로 폴더가 열립니다.

    ```
    Export Catalog는 프로젝트의 스프라이트와 프리팹마다 GUID, 이름, 미리보기 이미지를 기록합니다.

    GGE는 이 GUID로 에셋을 구분하며, `.gridmap` 에도 GUID가 저장됩니다.

    스프라이트 시트 안의 스프라이트도 GUID와 localId로 구분됩니다.
    ```

    ![1](docs/img/1_export.png)

3. GGE를 실행해 File->New... 를 누르고 셀 크기를 지정합니다.
    - Cell Size : 배치 영역 셀의 크기
    - Cell Gap : 셀 사이의 간격
    - Pivot Mode : Unity에서 프리팹의 기준점 방식 지정
        - Bounds : Pivot을 사용합니다. 이 모드에서 그린 영역의 크기가 달라지면 기준점이 달라질 수 있습니다. 맵 크기가 정확히 정해졌을 때나 피벗을 칠한 영역을 기준으로 할 때 사용합니다.
        - Grid Origin : Origin Cell을 사용합니다. 기준점을 Origin Cell칸의 좌측 하단 모서리에 지정합니다. 실시간으로 수정을 많이 하는 상황과 같이 기준 위치가 바뀌지 않아야 할 때 사용합니다.
    - Pivot(0 ~ 1) : (Bounds) 그려진 영역의 전체 크기 기준. (0, 0일 때 왼쪽 하단, 0.5, 0.5일 때 가운데)
    - Origin Cell : (Grid Origin) 왼쪽 아래 모서리가 기준점이 되는 칸.

    자세한 내용은 [맵 설정](#맵-설정-ctrlshiftm) 에서 확인할 수 있습니다.

    ![3](docs/img/4_2_new_grid_2.png)

4. 팔레트에서 에셋을 선택 후 맵을 그리고 Unity 프로젝트의 Assets 폴더에 저장합니다 (Ctrl+S).

5. 저장 후 Unity 에디터에서 .gridmap 파일 선택 후 **Generate Prefabs** 를 누릅니다.
생성이 완료되면 새로운 폴더가 만들어지고 해당 폴더 안에 프리팹이 생성됩니다.

    ![4](docs/img/8_generate.png)

6. 만들어진 프리팹을 확인한 후 씬에 배치합니다.

    Tools/GridMap/AutoGenerate 이 켜져있으면 GGE에서 저장 시 바로 프리팹이 재생성되며 유니티 에디터에 바로 보입니다.

    ![5](docs/img/9_placeScene.png)


> Unity에서 에셋이 추가되거나 변경되었다면 Export Catalog를 다시 실행하고 GGE에서 File->Reload Catalog(F5)를 눌러 다시 불러와야 합니다.

## 기능
### 화면 구성

아래 창들은 메뉴바의 Window에서 켜고 끌 수 있습니다.

![6](docs/img/3_panels_num_3.png)

> Info, Console, Navigator는 기본으로 꺼져있습니다.

### 1. 도구(Tool)
- M: 이동 도구
- B: 그리기 도구 (우클릭으로 지우기)
- E: 지우기 도구
- ◻: 사각형 도구
- ■: 채운 사각형 도구
- S: 선택 도구

그리기 / 지우기

![7](docs/img/1_drawerase.gif)

선택 후 끌어서 이동

![8](docs/img/3_selectmove.gif)

사각형 도구 (또는 그리기, 지우기 모드에서 Shift+드래그, Ctrl+Shift+드래그)
- 우클릭 드래그 또는 지우기 도구에서는 셀이 사각형으로 지워집니다. (아래 gif는 그리는 모습만 보여줍니다)
- 드래그 도중 Esc 시 취소됩니다.

![9](docs/img/3_rect.gif)

### 2. 정보(Info)
- 마우스 위치
- 창 크기
- 마우스 월드 위치
- 마우스 셀 위치
- 마우스 셀 사이 위치 여부 (Cell Gap이 0보다 클 때)
- 카메라 줌
- 카메라 오프셋
- FPS

### 3. 4. 레이어(Layer), 팔레트(Palette)
- 팔레트 창에 카탈로그 내용(Unity 프로젝트 내 에셋)이 들어갑니다.

- 검색으로 에셋을 찾을 수 있습니다.
    - floor 또는 unknown이 포함된 에셋
        - ![10](docs/img/search_flun.png)
    - u 가 포함된 에셋을 제외
        - ![11](docs/img/search_exu.png)

- 팔레트에서 에셋을 선택해 배치하면 자동으로 레이어가 생성됩니다. 레이어는 에셋별로 생성됩니다.

- 레이어를 선택하고 Delete 키를 누르거나, 우클릭 후 Delete를 눌러 레이어를 삭제할 수 있습니다.

- 레이어 드래그 앤 드롭으로 위치를 바꿀 수 있습니다. 위에 있는 레이어가 앞에 그려지며, Unity에서는 타일 레이어의 Sorting Order가 적용됩니다.


    레이어를 드래그해서 가장 위로 옮기는 중

    ![12](docs/img/layerdrag.gif)

### 5. 콘솔(Console)

- 열기, 저장, 카탈로그 불러오기 기록과 오류가 표시됩니다.

### 6. 경고(Warning)
- 현재 맵에서 Unity로 보낼 때 문제가 될 수 있는 내용이 표시됩니다.

    - **Map** : Pivot이 0 ~ 1 범위를 벗어난 경우 (파일을 직접 수정한 경우 등).
        - Unity에서는 0 ~ 1로 잘려서 적용됩니다. 맵 설정(Ctrl+Shift+M)에서 고칠 수 있습니다.
        - Grid Origin 모드에선 Pivot을 사용하지 않기 때문에 표시되지 않습니다.
    - **Load** : 카탈로그에 없는 에셋, Sprite가 아닌 에셋, 카탈로그를 찾지 못한 경우.
        - 에셋의 경우 Unity에서 카탈로그를 다시 Export한 후 File->Reload Catalog(F5)를 누르면 해결됩니다.
        - 카탈로그를 찾지 못한 경우 새로 생성한 맵이 Unity 프로젝트의 Assets 폴더 안에 있는지, Export Catalog를 실행했는지 확인합니다.

    - **Overlap** : 같은 종류(타일끼리, 오브젝트끼리)의 레이어에 같은 칸에 놓인 셀이 있는 경우.
        - 항목을 누르면 해당 위치로 이동합니다.
        - 다른 종류가 같은 칸에 놓인 것은 경고하지 않습니다.

    - **Duplicate id** : 같은 종류 안에 이름이 같은 레이어가 있는 경우.
        - Unity에서 하나로 합쳐지므로 의도하지 않은 경우 이름을 바꿔야 합니다.

### 7. 네비게이터 (Navigator)
- 이 맵에서 칠한 영역의 전체 모습을 보여줍니다.
- 마우스로 클릭한 위치로 바로 이동하거나, 드래그해서 움직일 수 있습니다.

    ![13](docs/img/7_navigate.gif)

### 그 외

#### 맵 설정 (Ctrl+Shift+M)

- 현재 맵의 Cell Size, Cell Gap, Pivot Mode, Pivot, Origin Cell 을 바꿉니다.

- **Keep Position** : Bounds 모드인 맵을 Grid Origin으로 바꿀 때 나타납니다. Unity에서 맵이 지금 위치에 그대로 있도록 Origin Cell을 맞춰줍니다.
    - 기존 기준점이 칸 모서리에 있지 않았다면 씬에 배치한 프리팹을 얼마나 옮겨야 하는지 알려줍니다. (이동해야 하는 칸이 한 칸보다 짧을 때)

    ![14](docs/img/e_keep_position.png)

    ![15](docs/img/e_keep_position_2.png)

    ![16](docs/img/e_keep_position_3.png)

#### Help
- 여기서 GGE의 버전을 확인하고 GGE Release 페이지, Unity 패키지 페이지를 열 수 있습니다.

    ![17](docs/img/8_help.png)

## 조작
### 마우스
| 입력 | 동작 |
|---|---|
|휠| 확대/축소 (커서 기준)|
|휠 클릭 드래그| 화면 이동|
|좌클릭 (그리기)| 그리기|
|좌클릭 (사각형)| 사각형 그리기|
|우클릭 (그리기)| 지우기|
|우클릭 (사각형)| 사각형 지우기|
|Shift+드래그 / Ctrl+Shift+드래그 (그리기, 지우기)| 사각형 / 채운 사각형 |
|좌클릭 (선택/이동)| 사각형 선택, 끌어서 이동|

### 키보드
| 입력 | 동작 |
|---|---|
|Ctrl+N / Ctrl+O| 새 맵 / 열기 |
|Ctrl+S / Ctrl+Shift+S| 저장 / 다른 이름으로 저장 |
|Ctrl+Z| 실행 취소 |
|Ctrl+Shift+Z / Ctrl+Y| 다시 실행 |
|Ctrl+T| 썸네일 표시 전환 |
|Ctrl+Shift+M| 맵 설정 (Cell Size, Cell Gap, Pivot Mode, Pivot, Origin Cell) |
|F5| 카탈로그 다시 불러오기 |
|B / S / M / E / R / Shift+R| 그리기 / 선택 / 이동 / 지우기 / 사각형 / 채운 사각형|
|Esc (사각형 그리는 도중)| 취소|
|Ctrl+A / Esc| 모두 선택 / 선택 해제|
|Delete| 선택한 셀 삭제 |
|Delete (레이어 창 사용 중에 레이어 선택)| 선택한 레이어 삭제 |
|방향키| 선택한 셀을 한 칸씩 이동|

## 참고 사항
- GUID는 에셋의 `.meta` 파일에 저장됩니다. `.meta` 없이 에셋을 복사하거나 지웠다가 다시 만들면 GUID가 바뀌어 맵에서 해당 에셋을 찾지 못합니다. ([6.Warning](#6-경고warning) 참고)
- 하나의 레이어에 하나의 에셋만 사용합니다.
- Sprite가 아닌 텍스처는 팔레트에서 회색으로 표시되며 배치할 수 없습니다.
- 카탈로그는 자동으로 갱신되지 않으므로 Unity에서 다시 내보낸 후 수동으로 갱신해야 합니다.
- Bounds 모드에서는 칠한 영역의 크기가 달라지면 프리팹의 기준점도 달라져 몇 칸 이동해 보일 수 있습니다. 이를 방지하기 위해 Grid Origin을 사용합니다. 자세한 내용은 [사용 방법 3.](#사용-방법) 에서 확인 가능합니다.
- Grid Origin은 패키지 버전 0.2.0 이상에서만 사용 가능합니다. 이전 버전의 패키지는 모두 Bounds를 사용합니다.
- GGE 0.3.0에서 저장된 맵은 GGE 0.2.1 이하에서는 열 수 없습니다.
- 0.3.0은 Windows용 실행 파일만 제공하며, Windows 10 / 11 에서만 테스트되었습니다.

## 주의 사항
- **GridMapCache/thumbs 폴더 내부 이미지는 Unity가 만든 미리보기 이미지로, 원본은 아니지만 해당 에셋의 모습을 그대로 보여줍니다. GridMapCache 폴더는 언제든 다시 만들 수 있으므로 공유해야 하는 경우 프로젝트의 .gitignore 에 /GridMapCache/ 를 추가하는 식으로 해당 폴더는 제외하는 것을 권장합니다.**

- **Generate Prefabs 버튼은 `*_Generated` 폴더의 내용을 덮어씁니다. 레이어의 자식 오브젝트는 다시 만들어지고, 배치된 오브젝트의 오버라이드는 사라지며, `*.gridmap` 에서 삭제한 레이어는 프리팹에서도 삭제됩니다. AutoGenerate(Tools/GridMap/AutoGenerate, 기본값 꺼짐)이 켜져있을 때 `*.gridmap`를 다시 가져올 때도 발생합니다. 따라서 재생성 이전에 백업해두는 것을 권장합니다.**

## 라이선스
GGE는 MIT License 하에 배포됩니다. [LICENSE](LICENSE) 파일을 참고 바랍니다.

서드파티 라이선스는 [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES.md) 파일을 참고 바랍니다.

'Unity', Unity 로고 및 기타 Unity 상표는 미국 및 기타 지역 내 Unity Technologies 또는 그 계열사의 상표 또는 등록상표입니다. GGE는 Unity Technologies 또는 그 계열사와 제휴, 후원 또는 보증 관계가 없습니다.