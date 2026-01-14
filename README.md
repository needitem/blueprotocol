# StarASIA DLL Trainer

Frida 스크립트(main.js)를 C++ DLL로 포팅한 버전

## 빌드 방법

### 필수 요구사항
- Visual Studio 2022 (또는 2019)
- Windows SDK
- MinHook 라이브러리

### MinHook 설치

#### 방법 1: vcpkg 사용 (권장)
```powershell
vcpkg install minhook:x64-windows
```

#### 방법 2: 직접 빌드
1. https://github.com/TsudaKageyu/minhook 에서 다운로드
2. Visual Studio로 빌드
3. `MinHook.x64.lib`를 `dll/lib/` 폴더에 복사

### 빌드

#### CMake 사용
```powershell
cd dll
mkdir build
cd build
cmake .. -A x64
cmake --build . --config Release
```

#### Visual Studio 사용
1. Visual Studio에서 `File > New > Project from Existing Code`
2. `dll/src` 폴더 선택
3. 프로젝트 타입: DLL
4. x64 Release로 설정
5. MinHook.lib 링크 추가
6. 빌드

## 사용 방법

1. 게임 실행
2. `Injector.exe` 실행 (또는 `Injector.exe StarASIA.dll`)
3. 게임에서 핫키 사용

## 핫키

| 키 | 기능 |
|----|------|
| Numpad 1 | 이동 속도 (1x ↔ 2x) |
| Numpad 2 | 점프 높이 (1x ↔ 1.5x) |
| Numpad 3 | 무한 회피 |
| Numpad 4 | 무한 스태미나 |
| Numpad 5 | 공격 속도 (1x ↔ 2x) |
| Numpad 6 | 스킬 게이지 무한 |
| Numpad 7 | 히트박스 확장 (5x) |
| Numpad 8 | 속도 +0.5x |
| Numpad 9 | 속도 -0.5x |
| END | DLL 언로드 |

## 파일 구조

```
dll/
├── src/
│   ├── dllmain.cpp          # DLL 진입점
│   ├── offsets.h            # RVA 오프셋
│   ├── globals.h            # 전역 설정
│   ├── core/
│   │   ├── hooks.h/cpp      # MinHook 래퍼
│   ├── features/
│   │   ├── movement.h/cpp   # 이동 + 점프
│   │   ├── combat.h/cpp     # 공격 속도 + 회피
│   │   ├── stamina.h/cpp    # 스태미나
│   │   ├── skills.h/cpp     # 스킬 게이지
│   │   └── hitbox.h/cpp     # 히트박스
│   └── gui/
│       └── hotkeys.h/cpp    # 단축키
└── injector/
    └── main.cpp             # 인젝터
```

## 주의사항

- 게임 업데이트 시 오프셋이 변경될 수 있음
- 안티치트에 탐지될 수 있음
- 교육/연구 목적으로만 사용
