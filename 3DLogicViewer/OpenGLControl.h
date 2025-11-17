#pragma once

#include <gl/GL.h>
#include <gl/GLU.h>
#include <vector>
#include <string>
#include <map>

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")

// 레이어 데이터 구조체
struct LayerData
{
    std::string name;
std::vector<float> vertices;
    std::vector<unsigned int> indices;
    bool visible;
    float color[3]; // RGB
};

// OpenGL 렌더링을 담당하는 클래스
class COpenGLControl
{
public:
    COpenGLControl();
    virtual ~COpenGLControl();

    // 초기화 및 정리
    BOOL InitOpenGL(HWND hWnd, CRect rect);
    void CleanupOpenGL();
    
    // 렌더링
    void Render();
    void Resize(int width, int height);
    
    // ODB++ 데이터 설정 (레이어별)
    void SetODBLayers(const std::vector<LayerData>& layers);
    void SetODBData(const std::vector<float>& vertices, const std::vector<unsigned int>& indices);
    void ClearData();

    // 레이어 제어
    void SetLayerVisible(int layerIndex, bool visible);
    bool IsLayerVisible(int layerIndex) const;
    int GetLayerCount() const;
    std::string GetLayerName(int layerIndex) const;

    // 카메라 제어
    void SetRotation(float x, float y, float z);
    void SetZoom(float zoom);
    void ResetView();

private:
    // OpenGL 컨텍스트
    HDC m_hDC;
    HGLRC m_hRC;
    HWND m_hWnd;

    // 뷰포트 크기
    int m_width;
    int m_height;

    // 카메라 파라미터
    float m_rotX;
    float m_rotY;
    float m_rotZ;
    float m_zoom;

    // 레이어 데이터
    std::vector<LayerData> m_layers;

    // 내부 헬퍼 함수
    void SetupPixelFormat();
    void InitializeGL();
    void DrawGrid();
    void DrawLayer(const LayerData& layer);
};
