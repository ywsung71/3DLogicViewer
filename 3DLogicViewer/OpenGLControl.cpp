#include "pch.h"
#include "OpenGLControl.h"
#include <cmath>

COpenGLControl::COpenGLControl()
    : m_hDC(NULL)
    , m_hRC(NULL)
    , m_hWnd(NULL)
    , m_width(0)
    , m_height(0)
    , m_rotX(30.0f)
    , m_rotY(45.0f)
    , m_rotZ(0.0f)
    , m_zoom(0.5f)  // 초기 줌을 0.5로 설정 (더 가까이)
{
}

COpenGLControl::~COpenGLControl()
{
    CleanupOpenGL();
}

BOOL COpenGLControl::InitOpenGL(HWND hWnd, CRect rect)
{
    m_hWnd = hWnd;
    m_width = rect.Width();
    m_height = rect.Height();

    // 디바이스 컨텍스트 가져오기
    m_hDC = ::GetDC(m_hWnd);
    if (!m_hDC)
        return FALSE;

    // 픽셀 포맷 설정
    SetupPixelFormat();

    // OpenGL 렌더링 컨텍스트 생성
    m_hRC = wglCreateContext(m_hDC);
    if (!m_hRC)
    {
  ::ReleaseDC(m_hWnd, m_hDC);
      return FALSE;
    }

    // 컨텍스트 활성화
    wglMakeCurrent(m_hDC, m_hRC);

    // OpenGL 초기화
    InitializeGL();

    return TRUE;
}

void COpenGLControl::SetupPixelFormat()
{
    PIXELFORMATDESCRIPTOR pfd = {
   sizeof(PIXELFORMATDESCRIPTOR),
    1,
        PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER,
        PFD_TYPE_RGBA,
        32,
        0, 0, 0, 0, 0, 0,
        0, 0, 0,
        0, 0, 0, 0,
        24,
 8,
        0,
        PFD_MAIN_PLANE,
        0, 0, 0, 0
    };

    int pixelFormat = ChoosePixelFormat(m_hDC, &pfd);
    SetPixelFormat(m_hDC, pixelFormat, &pfd);
}

void COpenGLControl::InitializeGL()
{
    glClearColor(0.2f, 0.2f, 0.2f, 1.0f);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);

    glShadeModel(GL_SMOOTH);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    GLfloat lightAmbient[] = { 0.3f, 0.3f, 0.3f, 1.0f };
    GLfloat lightDiffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat lightPosition[] = { 5.0f, 5.0f, 10.0f, 1.0f };

 glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
 glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

    Resize(m_width, m_height);
}

void COpenGLControl::CleanupOpenGL()
{
    if (m_hRC)
    {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(m_hRC);
        m_hRC = NULL;
    }

    if (m_hDC && m_hWnd)
    {
        ::ReleaseDC(m_hWnd, m_hDC);
 m_hDC = NULL;
  }
}

void COpenGLControl::Resize(int width, int height)
{
    if (height == 0)
        height = 1;

 m_width = width;
    m_height = height;

    wglMakeCurrent(m_hDC, m_hRC);

    glViewport(0, 0, width, height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    GLfloat aspectRatio = (GLfloat)width / (GLfloat)height;
    gluPerspective(45.0f, aspectRatio, 0.1f, 1000.0f);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void COpenGLControl::Render()
{
    if (!m_hRC || !m_hDC)
        return;

  wglMakeCurrent(m_hDC, m_hRC);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // 카메라 거리 수정: PCB 크기(100x80)를 고려하여 150 거리로 설정
    gluLookAt(0.0, 0.0, 150.0 * m_zoom,
        0.0, 0.0, 0.0,
        0.0, 1.0, 0.0);

    glRotatef(m_rotX, 1.0f, 0.0f, 0.0f);
 glRotatef(m_rotY, 0.0f, 1.0f, 0.0f);
    glRotatef(m_rotZ, 0.0f, 0.0f, 1.0f);

    DrawGrid();

    // ???? ??????
    for (const auto& layer : m_layers)
    {
   if (layer.visible)
        {
   DrawLayer(layer);
        }
    }

    SwapBuffers(m_hDC);
}

void COpenGLControl::DrawGrid()
{
 glDisable(GL_LIGHTING);
    glColor3f(0.3f, 0.3f, 0.3f);

    // 그리드 크기를 PCB 크기(100x80)에 맞게 확장
    glBegin(GL_LINES);
    // X방향 그리드 (-60 ~ 60, 10mm 간격)
    for (int i = -6; i <= 6; i++)
    {
        glVertex3f((float)i * 10.0f, 0.0f, -60.0f);
      glVertex3f((float)i * 10.0f, 0.0f, 60.0f);
    }
    
    // Z방향 그리드 (-60 ~ 60, 10mm 간격)
    for (int i = -6; i <= 6; i++)
    {
     glVertex3f(-60.0f, 0.0f, (float)i * 10.0f);
   glVertex3f(60.0f, 0.0f, (float)i * 10.0f);
    }
    glEnd();

 glEnable(GL_LIGHTING);
}

void COpenGLControl::DrawLayer(const LayerData& layer)
{
if (layer.vertices.empty() || layer.indices.empty())
     return;

    glEnable(GL_LIGHTING);
    glColor3f(layer.color[0], layer.color[1], layer.color[2]);

    // 솔리드 렌더링
    glBegin(GL_TRIANGLES);
for (size_t i = 0; i < layer.indices.size(); i += 3)
    {
        for (int j = 0; j < 3; j++)
     {
            unsigned int idx = layer.indices[i + j] * 3;
    if (idx + 2 < layer.vertices.size())
    {
          glVertex3f(layer.vertices[idx], layer.vertices[idx + 1], layer.vertices[idx + 2]);
}
        }
    }
    glEnd();

    // 와이어프레임 오버레이
    glDisable(GL_LIGHTING);
    glColor3f(0.0f, 0.0f, 0.0f); // 검은색 외곽선
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    glLineWidth(1.0f);

    glBegin(GL_TRIANGLES);
    for (size_t i = 0; i < layer.indices.size(); i += 3)
  {
        for (int j = 0; j < 3; j++)
      {
  unsigned int idx = layer.indices[i + j] * 3;
            if (idx + 2 < layer.vertices.size())
            {
       glVertex3f(layer.vertices[idx], layer.vertices[idx + 1], layer.vertices[idx + 2]);
            }
        }
 }
    glEnd();

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_LIGHTING);
}

void COpenGLControl::SetODBLayers(const std::vector<LayerData>& layers)
{
    m_layers = layers;
}

void COpenGLControl::SetODBData(const std::vector<float>& vertices, const std::vector<unsigned int>& indices)
{
    // 단일 레이어로 변환
    m_layers.clear();
    
    LayerData layer;
    layer.name = "default";
    layer.vertices = vertices;
    layer.indices = indices;
    layer.visible = true;
    layer.color[0] = 0.0f;
    layer.color[1] = 0.7f;
    layer.color[2] = 0.0f;
  
    m_layers.push_back(layer);
}

void COpenGLControl::ClearData()
{
    m_layers.clear();
}

void COpenGLControl::SetLayerVisible(int layerIndex, bool visible)
{
    if (layerIndex >= 0 && layerIndex < (int)m_layers.size())
    {
    m_layers[layerIndex].visible = visible;
    }
}

bool COpenGLControl::IsLayerVisible(int layerIndex) const
{
  if (layerIndex >= 0 && layerIndex < (int)m_layers.size())
  {
        return m_layers[layerIndex].visible;
    }
  return false;
}

int COpenGLControl::GetLayerCount() const
{
    return (int)m_layers.size();
}

std::string COpenGLControl::GetLayerName(int layerIndex) const
{
    if (layerIndex >= 0 && layerIndex < (int)m_layers.size())
    {
        return m_layers[layerIndex].name;
    }
    return "";
}

void COpenGLControl::SetRotation(float x, float y, float z)
{
    m_rotX = x;
    m_rotY = y;
    m_rotZ = z;
}

void COpenGLControl::SetZoom(float zoom)
{
    m_zoom = zoom;
 if (m_zoom < 0.1f)
        m_zoom = 0.1f;
    if (m_zoom > 10.0f)
m_zoom = 10.0f;
}

void COpenGLControl::ResetView()
{
 m_rotX = 30.0f;
    m_rotY = 45.0f;
    m_rotZ = 0.0f;
    m_zoom = 1.0f;
}
