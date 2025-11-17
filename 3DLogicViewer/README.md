# 3D Logic Viewer - ODB++ Viewer with OpenGL

## 개요
이 프로젝트는 MFC 기반의 ODB++ 파일 뷰어입니다. OpenGL을 사용하여 PCB 데이터를 3D로 시각화합니다.

## 구현된 기능

### 1. OpenGL 렌더링 클래스 (COpenGLControl)
- **파일**: `OpenGLControl.h`, `OpenGLControl.cpp`
- **기능**:
  - Picture Control에 OpenGL 컨텍스트 초기화
  - 3D 지오메트리 렌더링
  - 조명 및 쉐이딩 설정
  - 그리드 표시
  - 카메라 제어 (회전, 줌)

### 2. ODB++ 로더 클래스 (CODBLoader)
- **파일**: `ODBLoader.h`, `ODBLoader.cpp`
- **기능**:
  - ODB++ 디렉토리 구조 파싱
  - Steps 및 Layers 읽기
  - 지오메트리 데이터 생성
  - 통합된 렌더링 데이터 제공

### 3. 메인 대화상자 기능
- **파일**: `3DLogicViewerDlg.h`, `3DLogicViewerDlg.cpp`
- **기능**:
  - ODB++ 프로젝트 로드 버튼
  - Picture Control에 OpenGL 통합
  - 실시간 렌더링 (30 FPS 타이머)
  - 마우스 인터랙션:
    - 좌클릭 드래그: 3D 모델 회전
    - 마우스 휠: 줌 인/아웃

## 사용 방법

### 1. 리소스 에디터에서 Picture Control 추가
Visual Studio의 리소스 에디터를 열고:
1. `IDD_MY3DLOGICVIEWER_DIALOG` 대화상자 열기
2. Picture Control 추가
3. Picture Control의 ID를 `IDC_PICTURE_OPENGL`로 설정
4. 원하는 크기와 위치로 조정

### 2. resource.h 파일 업데이트
리소스 에디터가 자동으로 생성하지만, 수동으로 확인:
```cpp
#define IDC_PICTURE_OPENGL    1001
#define IDC_BUTTON_LOAD_ODBP   1002
```

### 3. 프로젝트 빌드
- Visual Studio에서 프로젝트 빌드
- OpenGL 라이브러리는 자동으로 링크됨 (opengl32.lib, glu32.lib)

### 4. 프로그램 실행
1. 애플리케이션 실행
2. "Load ODB++" 버튼 클릭
3. ODB++ 프로젝트 디렉토리 선택
4. 3D 뷰에서 모델 확인

### 5. 마우스 컨트롤
- **좌클릭 + 드래그**: 모델 회전
- **마우스 휠**: 줌 인/아웃

## ODB++ 디렉토리 구조
프로그램은 다음 ODB++ 구조를 기대합니다:
```
ODB++_Project/
├── matrix/
│   └── matrix
└── steps/
    └── pcb/
        └── layers/
            ├── top
            ├── bottom
   └── ...
```

## 추가 개선 사항 (향후 작업)

### ODB++ 파싱 완성
현재 구현은 간단한 지오메트리를 생성합니다. 실제 ODB++ 파싱을 위해:
- Features 파일 파싱 (LINE, PAD, SURFACE, ARC 등)
- Symbols 처리
- Attributes 읽기
- 정확한 좌표 변환

### 렌더링 개선
- 레이어별 색상 구분
- 레이어 선택/토글 기능
- 와이어프레임/솔리드 모드 전환
- 측정 도구
- 부품 정보 표시

### UI 개선
- 레이어 리스트 뷰
- 뷰 컨트롤 버튼 (Top, Bottom, Fit to Window)
- 프로그레스 바
- 상태 표시줄

## 문제 해결

### "Picture Control을 찾을 수 없습니다" 오류
- 리소스 에디터에서 Picture Control을 추가하고 ID를 `IDC_PICTURE_OPENGL`로 설정했는지 확인

### OpenGL 초기화 실패
- 그래픽 드라이버가 최신인지 확인
- 픽셀 포맷이 지원되는지 확인

### ODB++ 로드 실패
- 선택한 디렉토리가 유효한 ODB++ 구조인지 확인
- matrix 및 steps 디렉토리가 존재하는지 확인

## 기술 스택
- **언어**: C++ (C++14)
- **프레임워크**: MFC (Microsoft Foundation Classes)
- **그래픽**: OpenGL 1.x (Legacy)
- **IDE**: Visual Studio

## 라이선스
이 프로젝트는 샘플 코드입니다.
