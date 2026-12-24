# ps2avrGB 펌웨어 빌드 환경 만들기

다른 Windows PC에서 이 저장소의 소스만 받아 펌웨어(hex 파일)를 빌드하고 키보드에 올리는 방법입니다.
처음 하는 사람도 따라 할 수 있도록 설치부터 확인까지 순서대로 적었습니다.

> 이 문서는 `firmware/ps2avrGB`(ps2avrGB 기판)만 다룹니다. `firmware/ps2avrGB4U`는 같은 방법으로 빌드할 수 있을 것으로 보이지만 확인하지 않았습니다.

## 한눈에 보기

| 순서 | 할 일 | 한 번만 하면 되나 |
|---|---|---|
| 1 | Git for Windows 설치 | 예 |
| 2 | WinAVR-20100110 설치 | 예 |
| 3 | 소스 받기 (`git clone`) | 예 |
| 4 | `build.cmd` 실행 → hex 파일 두 개 | 고칠 때마다 |
| 5 | 키보드에 올리기 | 시험할 때마다 |

확인한 환경은 Windows 11, Git 2.47, WinAVR-20100110(avr-gcc 4.3.3)입니다.

## 1. Git for Windows

<https://git-scm.com/download/win>에서 받아 설치합니다. 설치 옵션은 기본값 그대로 두면 됩니다.

## 2. WinAVR-20100110 설치

### 왜 이 버전이어야 하나

이 펌웨어는 avr-gcc 4.3.3이 들어 있는 **WinAVR-20100110**으로 빌드합니다. 다른 버전을 쓰면 안 되는 이유는 두 가지입니다.

- **플래시 크기 한계.** 펌웨어 코드는 0x6580(25,984바이트) 앞에서 끝나야 합니다. 그 뒤는 듀얼 액션·키맵·매크로 설정 영역입니다. 스플릿 빌드의 여유는 2.1.0 이 880바이트입니다(2.0.2 에서 쓰지 않는 printf 코드를 빼서 2.0.1 의 402바이트보다 늘었습니다). 컴파일러가 바뀌면 코드 크기가 달라져 한계를 넘을 수 있습니다.
- **결과를 비교할 수 있음.** 수정 전 소스를 이 컴파일러로 빌드하면 원작자가 배포한 1.5.0 hex와 바이트 단위로 같습니다. 같은 컴파일러를 써야 "내가 고친 것만 바뀌었다"를 확인할 수 있습니다.

### 설치

1. <https://sourceforge.net/projects/winavr/files/WinAVR/20100110/>에서 `WinAVR-20100110-install.exe`를 받습니다.
2. 실행하고 설치 폴더는 기본값 `C:\WinAVR-20100110`을 그대로 둡니다.
    - 다른 폴더에 설치했다면 4단계에서 `WINAVR` 환경 변수로 알려 줍니다.
    - 공백과 한글이 없는 경로에 설치하세요. 오래된 도구라 공백이나 한글이 든 경로에서는 실패할 수 있습니다.
3. 설치 옵션 화면의 **"Add Directories to PATH"는 끄는 것을 권합니다.**
    - WinAVR에는 오래된 Unix 도구(`find`, `sort`, `sh` 등)가 들어 있습니다. PATH에 넣으면 Windows의 같은 이름 명령이나 Git의 도구 대신 이것이 실행됩니다.
    - `build.cmd`는 PATH에 없어도 WinAVR를 찾아 씁니다.
4. 설치가 끝나면 cmd 창에서 버전을 확인합니다.

```cmd
"C:\WinAVR-20100110\bin\avr-gcc.exe" --version
```

첫 줄이 `avr-gcc.exe (WinAVR 20100110) 4.3.3`이면 맞습니다.

## 3. 소스 받기

공백과 한글이 없는 폴더에 받습니다. 아래 예는 `C:\work\ps2avrU`입니다.

```cmd
git clone https://github.com/66v/ps2avrU.git C:\work\ps2avrU
```

### 브랜치와 태그

| 이름 | 내용 |
|---|---|
| `master` | **최신.** 2.1.0 (2.0.2 + 커스텀 매크로 20칸, 퀵 매크로 16칸) |
| 태그 `V2.1.0` | 2.1.0 |
| 태그 `V2.0.2` | 2.0.2 (2.0.1 + 키보드가 멈췄을 때 자동 복구) |
| 태그 `V2.0.1` | 2.0.1 (2.0.0 + 스플릿 반대쪽 절반 통신 복구) |
| 태그 `V2.0.0` | 2.0.0 (퀵 매크로 쉼 키·칸 이어 쓰기, 키보드 고유 ID, 커스텀 매크로 이어 쓰기) |
| 태그 `V1.6.1` | 2.0.0 으로 이름을 정하기 전의 개발 버전. 키보드 고유 ID 까지 |
| 태그 `V1.6.0` | 2.0.0 으로 이름을 정하기 전의 개발 버전. 퀵 매크로 쉼 키·칸 이어 쓰기까지 |
| 태그 `V1.5.2`, `V1.5.1` | 버그 수정 버전 |
| 태그 `V1.5.0` | 원작자가 배포한 1.5.0 |

이 문서의 `build.cmd` 사용법(`dist` 폴더에 버전별로 내기)은 `master` 기준입니다. 그 전 브랜치와 태그에는 `build.cmd` 가 없거나, 결과를 `firmware\ps2avrGB\bin` 에 냅니다.

특정 버전을 빌드하려면 그 태그로 바꿉니다. 예: `git -C C:\work\ps2avrU checkout V1.5.2`

## 4. 빌드

cmd 창에서 `build.cmd`를 실행합니다. 어느 폴더에서 실행해도 됩니다.

```cmd
C:\work\ps2avrU\firmware\ps2avrGB\build.cmd
```

WinAVR를 기본 폴더가 아닌 곳에 설치했다면, 같은 cmd 창에서 먼저 `WINAVR` 환경 변수에 설치 폴더를 넣습니다.

```cmd
set WINAVR=D:\tools\WinAVR-20100110
```

성공하면 이렇게 나옵니다. 아래는 2.0.0 의 예이고, 크기 숫자는 버전마다 다릅니다.

```
Building ps2avrGB 2.0.0
[split] ok  flash=25118 bytes  (limit 25984, free 866)  warnings=0
[normal] ok  flash=24448 bytes  (limit 25984, free 1536)  warnings=0

Built ps2avrGB 2.0.0:
  C:\work\ps2avrU\dist\ps2avrGB-2.0.0\ps2avrGB_split_NKRO_2.0.0.hex  (split keyboards)
  C:\work\ps2avrU\dist\ps2avrGB-2.0.0\ps2avrGB_NKRO_2.0.0.hex        (normal boards: numpad, etc.)
  C:\work\ps2avrU\dist\ps2avrGB-2.0.0.zip
```

결과는 저장소 맨 위의 `dist` 폴더에 **펌웨어 버전별로** 나옵니다. 버전은 `firmware\ps2avrGB\version.h` 에서 읽습니다.

| 파일 | 내용 |
|---|---|
| `dist\ps2avrGB-<버전>\ps2avrGB_split_NKRO_<버전>.hex` | 스플릿 키보드용 (`SPLIT=1` 빌드) |
| `dist\ps2avrGB-<버전>\ps2avrGB_NKRO_<버전>.hex` | 넘패드 등 일반 기판용 |
| `dist\ps2avrGB-<버전>.zip` | 위 두 파일을 묶은 것. 다른 사람에게 줄 때 씁니다 |
| `dist\logs\build_split.log`, `build_normal.log` | 마지막 빌드의 컴파일러 출력 |

- 같은 버전을 다시 빌드하면 그 버전 폴더의 hex 와 zip 을 새로 만듭니다. 다른 버전 폴더는 그대로 둡니다.
- `dist` 폴더는 `.gitignore` 대상이라 커밋되지 않습니다.
- 결과를 다른 폴더에 두려면 폴더를 인자로 줍니다. 예: `build.cmd D:\out\fw`. 이때는 zip 을 만들지 않고, 로그도 그 폴더에 둡니다.

### build.cmd가 하는 일

1. `version.h` 에서 펌웨어 버전을 읽습니다.
2. WinAVR를 찾습니다. `WINAVR` 환경 변수가 있으면 그 폴더를 쓰고, 없으면 `C:\WinAVR-20100110`을 씁니다.
3. 스크립트가 도는 동안만 WinAVR의 `bin`, `utils\bin`을 PATH 맨 앞에 둡니다. 사용자의 PATH는 바꾸지 않습니다. WinAVR 에 이름이 같은 Unix 도구(`find`, `tar` 등)가 있어서, Windows 의 `findstr`, `find`, `tar` 는 전체 경로로 부릅니다.
4. 스플릿용(`make SPLIT=1 ps2avrGB.hex`)과 일반용(`make ps2avrGB.hex`)을 차례로 빌드합니다. 빌드마다 앞 빌드의 오브젝트 파일을 지웁니다.
5. 빌드마다 코드 크기를 avr-size로 재서 25,984바이트 한계를 넘으면 실패로 끝냅니다. 경고 수도 보여 줍니다.
6. hex 를 버전 이름을 붙여 `dist\ps2avrGB-<버전>` 에 복사하고 zip 으로 묶습니다.
7. 끝나면 중간 파일(`.o`, `.lst`, `.elf`, `.map`)을 지웁니다.

## 5. 빌드 결과 확인

같은 소스를 빌드하면 아래 해시가 나와야 합니다. 같으면 이 PC의 빌드 환경이 원래 PC와 같다는 뜻입니다.

```cmd
certutil -hashfile C:\work\ps2avrU\dist\ps2avrGB-2.0.0\ps2avrGB_split_NKRO_2.0.0.hex SHA256
```

```cmd
certutil -hashfile C:\work\ps2avrU\dist\ps2avrGB-2.0.0\ps2avrGB_NKRO_2.0.0.hex SHA256
```

| 버전 | 스플릿용 SHA-256 | 일반용 SHA-256 |
|---|---|---|
| 2.0.0 | `6aad2eda5588ca8a46a18b918d9c6cd70a12d46650d05630c69f8b9dac6aaabb` | `84474e63fae8e079e7411c3c8d7aef808078c417b2697c8f19c0608679585dd5` |
| 2.0.1 | `64bf51acc000e7437b7d4860136e21eec223913147476361a8bee3cff7093c24` | `d2b3d054baec325ec501358e2d0e5c035e1ad653d4db6b6c3ffa90b606ad1cc2` |
| 2.0.2 | `5598010819d04adce8d70e77f151c4395512967ac827b66c75dab742968630d5` | `683557fd0511b891d38ecd198a2629110f4d969a7f76934ce3238067f77845a9` |
| 2.1.0 | `10a822079e960ed5f4b77b6515bb07fe54dd4479b9aff717b537428a60685ff1` | `2ef1920d90fbdca43bdf8c11a3bd4a1dbc340621e1855c096a797a7c4c16d45f` |

소스를 고친 뒤에는 당연히 해시가 달라집니다. 그때는 `flash=` 크기가 한계 안인지, `warnings=0`인지를 봅니다.

## 6. 키보드에 올리기

필요한 것:

- `bm.exe`: 새 설정 프로그램 [Bootmapper-Rust](https://github.com/66v/Bootmapper-Rust)의 명령줄 도구. 키보드를 부트로더로 넘기고 설정을 백업하는 데 씁니다.
- `bootloadHID.exe`: 이 저장소의 `firmware\ps2avrGB` 폴더에 들어 있습니다. hex 파일을 부트로더에 씁니다.

> 펌웨어 hex는 0x0000부터 코드 끝까지만 덮어씁니다. 키맵, 커스텀 매크로, 듀얼 액션, 퀵 매크로 설정은 그대로 남습니다. 그래도 올리기 전에 백업해 두기를 권합니다.

### 순서

1. 연결된 키보드와 번호, 펌웨어 버전을 확인합니다. `0: ps2avrGB 2.0.0`처럼 나오고, 스플릿 키보드는 이름이 "ps2avrGB split"으로 보입니다.

    ```cmd
    bm list
    ```

2. 설정을 백업합니다. `-d` 뒤의 번호는 1번에서 확인한 번호입니다.

    ```cmd
    bm -d 0 save keymap C:\work\backup\keymap.hex
    ```

    ```cmd
    bm -d 0 save macro C:\work\backup\macro.hex
    ```

    ```cmd
    bm -d 0 save dualaction C:\work\backup\dualaction.hex
    ```

    ```cmd
    bm -d 0 save qmacro C:\work\backup\qmacro.json
    ```

3. 그 키보드만 부트로더로 넘깁니다.

    ```cmd
    bm -d 0 bootloader enter
    ```

4. 기판에 맞는 hex를 씁니다. `-r`은 다 쓴 뒤 펌웨어로 돌아가라는 뜻입니다.

    ```cmd
    C:\work\ps2avrU\firmware\ps2avrGB\bootloadHID.exe -r C:\work\ps2avrU\dist\ps2avrGB-2.0.0\ps2avrGB_NKRO_2.0.0.hex
    ```

5. 펌웨어로 돌아오면 버전을 확인합니다. 넘패드는 4초, 스플릿은 12초쯤 걸렸습니다.

    ```cmd
    bm list
    ```

6. 설정이 그대로인지 백업과 비교합니다. 나머지 종류도 같은 방법으로 비교합니다.

    ```cmd
    bm -d 0 compare keymap C:\work\backup\keymap.hex
    ```

### 주의할 점

- **기판에 맞는 hex를 고르세요.** 일반용 펌웨어는 스플릿의 반대쪽 절반(MCP23018)을 읽지 않으므로, 스플릿 키보드에 올리면 반대쪽 키가 동작하지 않습니다(소스로 판단했고 시험하지는 않았습니다). 잘못 올렸으면 3~4단계를 맞는 hex로 다시 하면 됩니다.
- **부트로더에는 한 대만 넘기세요.** `bootloadHID.exe`는 처음 찾은 부트로더 장치에 씁니다. 두 대가 동시에 부트로더에 있으면 어느 쪽에 쓸지 고를 수 없습니다.
- **hex 파일 경로에 한글을 피하세요.** 원래 PC에서는 만일을 위해 영문 경로에 복사한 뒤 올렸습니다.
- 원래 PC에서 펌웨어를 올릴 때는 예전 Bootmapper Client에 들어 있던 `gbmgr.exe -r <hex>`를 썼습니다. 명령 형식은 `bootloadHID.exe`와 같지만, 이 저장소의 `bootloadHID.exe`로 올리는 것은 아직 해 보지 않았습니다.
- 부트로더로 넘긴 뒤 올리지 않고 그냥 돌아가려면 `bm -d 0 bootloader leave`를 씁니다.

## 7. 자주 겪는 문제

| 증상 | 원인과 해결 |
|---|---|
| `WinAVR not found` | WinAVR가 `C:\WinAVR-20100110`에 없습니다. `set WINAVR=<설치 폴더>` 후 다시 실행합니다. |
| `git status`에 `ps2avrGB.eep`가 지워졌다고 나옴 | `go.bat`, `release.bat`처럼 `make clean`을 쓰는 예전 스크립트를 실행한 것입니다. `make clean`은 git이 추적하는 `ps2avrGB.eep`까지 지웁니다. `git -C C:\work\ps2avrU checkout -- firmware/ps2avrGB/ps2avrGB.eep`로 되살리고, 빌드는 `build.cmd`로 합니다. |
| Git Bash에서 `make`가 `.eep` 단계에서 실패 | makefile의 기본 대상은 `.eep`까지 만드는데, 이 단계가 Git Bash에서 실패합니다. cmd 창에서 `build.cmd`를 쓰세요. `build.cmd`는 `.hex`만 만듭니다. |
| `FLASH LIMIT EXCEEDED` | 고친 코드가 너무 커서 설정 영역(0x6580~)을 침범합니다. 이대로 올리면 듀얼 액션 설정이 코드로 덮입니다. 코드를 줄여야 합니다. |
| 다른 명령(`find` 등)이 이상하게 동작 | WinAVR 설치 때 "Add Directories to PATH"를 켠 경우입니다. 시스템 환경 변수 PATH에서 `C:\WinAVR-20100110\bin`, `C:\WinAVR-20100110\utils\bin`을 빼세요. |

## 8. 편집기 설정 (선택)

VS Code의 C/C++ 확장이 AVR 헤더를 찾도록 `.vscode/c_cpp_properties.json`이 `AVR32_HOME` 환경 변수를 씁니다. 빌드에는 필요 없고 편집기의 자동 완성에만 쓰입니다.

```cmd
setx AVR32_HOME C:\WinAVR-20100110
```

`setx`는 새로 여는 창부터 적용되므로 VS Code를 다시 시작합니다.
