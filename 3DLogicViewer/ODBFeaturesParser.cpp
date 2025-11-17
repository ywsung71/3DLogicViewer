#include "pch.h"
#include "ODBFeaturesParser.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

CODBFeaturesParser::CODBFeaturesParser()
    : m_lineCount(0)
    , m_padCount(0)
    , m_arcCount(0)
    , m_surfaceCount(0)
{
}

CODBFeaturesParser::~CODBFeaturesParser()
{
}

BOOL CODBFeaturesParser::ParseFeatures(const CString& featuresFilePath,
     ODBFeaturesData& featuresData)
{
    m_lastError.Empty();
 m_lineCount = 0;
    m_padCount = 0;
    m_arcCount = 0;
  m_surfaceCount = 0;
    
    // 파일 존재 확인
    if (GetFileAttributes(featuresFilePath) == INVALID_FILE_ATTRIBUTES)
    {
        m_lastError = _T("Features 파일을 찾을 수 없습니다: ") + featuresFilePath;
        return FALSE;
    }
    
    // 파일 열기
    std::wifstream file((LPCTSTR)featuresFilePath);
    if (!file.is_open())
 {
      m_lastError = _T("Features 파일을 열 수 없습니다");
        return FALSE;
    }
    
    std::wstring line;
    int lineNum = 0;
    
while (std::getline(file, line))
    {
    lineNum++;
        line = TrimString(line);
        
        // 빈 줄이나 주석 건너뛰기
        if (line.empty() || line[0] == L'#')
            continue;
        
   // Feature 타입에 따라 파싱
      wchar_t featureType = line[0];
      
        switch (featureType)
        {
        case L'L':  // LINE
            if (!ParseLine(line, featuresData))
{
    m_lastError.AppendFormat(_T("경고: %d번 줄 LINE 파싱 실패\n"), lineNum);
      }
            else
            {
         m_lineCount++;
            }
   break;
            
        case L'P':  // PAD
      if (!ParsePadFeature(line, featuresData))
          {
    m_lastError.AppendFormat(_T("경고: %d번 줄 PAD 파싱 실패\n"), lineNum);
            }
   else
        {
    m_padCount++;
   }
   break;
  
        case L'A':// ARC
   if (!ParseArcFeature(line, featuresData))
{
                m_lastError.AppendFormat(_T("경고: %d번 줄 ARC 파싱 실패\n"), lineNum);
        }
else
            {
            m_arcCount++;
         }
  break;
  
   case L'S':  // SURFACE
        if (!ParseSurfaceFeature(line, file, featuresData))
            {
             m_lastError.AppendFormat(_T("경고: %d번 줄 SURFACE 파싱 실패\n"), lineNum);
      }
            else
          {
m_surfaceCount++;
     }
            break;
            
        case L'T':  // TEXT
            if (!ParseTextFeature(line, featuresData))
     {
     m_lastError.AppendFormat(_T("경고: %d번 줄 TEXT 파싱 실패\n"), lineNum);
    }
   break;
            
      default:
            // 알 수 없는 feature 타입
      break;
     }
    }
    
    file.close();
    
    // 통계 출력
    if (m_lineCount > 0 || m_padCount > 0 || m_arcCount > 0 || m_surfaceCount > 0)
    {
        m_lastError.Empty();  // 성공
        return TRUE;
    }
    
    m_lastError = _T("유효한 feature를 찾을 수 없습니다");
  return FALSE;
}

bool CODBFeaturesParser::ParseLine(const std::wstring& line, ODBFeaturesData& data)
{
    // 형식: L [x1] [y1] [x2] [y2] [symbol] [polarity] [attributes]
    auto tokens = SplitString(line);
    
    if (tokens.size() < 6)
 return false;
    
    ODBLine lineFeature;
    lineFeature.type = ODBFeatureType::LINE;
    lineFeature.x1 = ParseFloat(tokens[1]);
  lineFeature.y1 = ParseFloat(tokens[2]);
    lineFeature.x2 = ParseFloat(tokens[3]);
    lineFeature.y2 = ParseFloat(tokens[4]);
    lineFeature.symbolName = std::string(tokens[5].begin(), tokens[5].end());
    
    if (tokens.size() >= 7)
    {
        lineFeature.polarity = ParsePolarity(tokens[6]);
    }
    else
    {
     lineFeature.polarity = ODBPolarity::POSITIVE;
    }
    
    data.lines.push_back(lineFeature);
 return true;
}

bool CODBFeaturesParser::ParsePadFeature(const std::wstring& line, ODBFeaturesData& data)
{
    // 형식: P [x] [y] [symbol] [polarity] [angle] [mirror] [attributes]
    auto tokens = SplitString(line);

    if (tokens.size() < 4)
        return false;
    
    ODBPad pad;
    pad.type = ODBFeatureType::PAD;
    pad.x = ParseFloat(tokens[1]);
    pad.y = ParseFloat(tokens[2]);
    pad.symbolName = std::string(tokens[3].begin(), tokens[3].end());
    
 if (tokens.size() >= 5)
    {
        pad.polarity = ParsePolarity(tokens[4]);
    }
    else
    {
        pad.polarity = ODBPolarity::POSITIVE;
    }
    
    if (tokens.size() >= 6)
    {
        pad.angle = ParseFloat(tokens[5]);
    }
    else
    {
        pad.angle = 0.0f;
    }
  
    if (tokens.size() >= 7)
    {
        pad.mirror = (tokens[6] == L"Y" || tokens[6] == L"YES");
    }
    else
    {
        pad.mirror = false;
    }
    
    data.pads.push_back(pad);
    return true;
}

bool CODBFeaturesParser::ParseArcFeature(const std::wstring& line, ODBFeaturesData& data)
{
    // 형식: A [x_start] [y_start] [x_end] [y_end] [x_center] [y_center] [symbol] [polarity] [clockwise]
    auto tokens = SplitString(line);
    
    if (tokens.size() < 8)
        return false;
    
 ODBArc arc;
    arc.type = ODBFeatureType::ARC;
    arc.xStart = ParseFloat(tokens[1]);
    arc.yStart = ParseFloat(tokens[2]);
    arc.xEnd = ParseFloat(tokens[3]);
    arc.yEnd = ParseFloat(tokens[4]);
    arc.xCenter = ParseFloat(tokens[5]);
    arc.yCenter = ParseFloat(tokens[6]);
 arc.symbolName = std::string(tokens[7].begin(), tokens[7].end());
    
    if (tokens.size() >= 9)
    {
  arc.polarity = ParsePolarity(tokens[8]);
    }
    else
    {
        arc.polarity = ODBPolarity::POSITIVE;
    }

    if (tokens.size() >= 10)
    {
        arc.clockwise = (tokens[9] == L"Y" || tokens[9] == L"YES");
    }
    else
  {
        arc.clockwise = true;
    }
    
    data.arcs.push_back(arc);
    return true;
}

bool CODBFeaturesParser::ParseSurfaceFeature(const std::wstring& firstLine,
          std::wifstream& file,
ODBFeaturesData& data)
{
    // 형식: S [polarity] [dcode] [attributes]
    //       OB [x] [y]  (Outline Begin)
    //    OS [x] [y]  (Outline Segment)
    //       OI [x] [y] [xc] [yc]  (Outline Island/Arc)
    //     OE  (Outline End)

    auto tokens = SplitString(firstLine);
    
    if (tokens.size() < 2)
        return false;
    
    ODBSurface surface;
    surface.type = ODBFeatureType::SURFACE;
    surface.polarity = ParsePolarity(tokens[1]);
  
    ODBSurface::Island currentIsland;
    currentIsland.isHole = false;
    bool inIsland = false;
    
 std::wstring line;
 while (std::getline(file, line))
    {
        line = TrimString(line);
        
     if (line.empty() || line[0] == L'#')
            continue;
        
        auto outlineTokens = SplitString(line);
        
     if (outlineTokens.empty())
  continue;
     
        if (outlineTokens[0] == L"OB")  // Outline Begin
     {
            if (outlineTokens.size() >= 3)
  {
      currentIsland.points.clear();
        currentIsland.points.push_back(ParseFloat(outlineTokens[1]));
    currentIsland.points.push_back(ParseFloat(outlineTokens[2]));
        inIsland = true;
            }
}
        else if (outlineTokens[0] == L"OS")  // Outline Segment
  {
   if (inIsland && outlineTokens.size() >= 3)
            {
        currentIsland.points.push_back(ParseFloat(outlineTokens[1]));
                currentIsland.points.push_back(ParseFloat(outlineTokens[2]));
    }
        }
        else if (outlineTokens[0] == L"OI")  // Outline Island (Arc)
        {
            // Arc를 직선 세그먼트로 근사
     if (inIsland && outlineTokens.size() >= 5)
      {
   float xEnd = ParseFloat(outlineTokens[1]);
       float yEnd = ParseFloat(outlineTokens[2]);
     // 간단히 끝점만 추가 (향후 아크 근사 구현 가능)
 currentIsland.points.push_back(xEnd);
        currentIsland.points.push_back(yEnd);
            }
        }
        else if (outlineTokens[0] == L"OE")  // Outline End
        {
            if (inIsland)
        {
     surface.islands.push_back(currentIsland);
 inIsland = false;
        }
 break;  // Surface 종료
}
    }
    
    if (!surface.islands.empty())
    {
        data.surfaces.push_back(surface);
   return true;
    }
    
    return false;
}

bool CODBFeaturesParser::ParseTextFeature(const std::wstring& line, ODBFeaturesData& data)
{
    // 형식: T [x] [y] [font] [polarity] [mirror] [text_string] [attributes]
    auto tokens = SplitString(line);
    
  if (tokens.size() < 6)
 return false;
    
    ODBText text;
    text.type = ODBFeatureType::TEXT;
    text.x = ParseFloat(tokens[1]);
    text.y = ParseFloat(tokens[2]);
    text.font = std::string(tokens[3].begin(), tokens[3].end());
    text.polarity = ParsePolarity(tokens[4]);
    text.mirror = (tokens[5] == L"Y" || tokens[5] == L"YES");
    
    if (tokens.size() >= 7)
    {
        text.text = std::string(tokens[6].begin(), tokens[6].end());
    }
    
    data.texts.push_back(text);
    return true;
}

BOOL CODBFeaturesParser::GenerateGeometry(const ODBFeaturesData& features,
     std::vector<float>& vertices,
           std::vector<unsigned int>& indices,
        float layerHeight)
{
    vertices.clear();
    indices.clear();
    
    // 각 feature 타입별로 지오메트리 생성
for (const auto& line : features.lines)
    {
    GenerateLineGeometry(line, layerHeight, vertices, indices);
    }
    
    for (const auto& pad : features.pads)
    {
        GeneratePadGeometry(pad, layerHeight, vertices, indices);
    }
    
    for (const auto& arc : features.arcs)
    {
        GenerateArcGeometry(arc, layerHeight, vertices, indices);
    }
    
    for (const auto& surface : features.surfaces)
    {
        GenerateSurfaceGeometry(surface, layerHeight, vertices, indices);
    }
    
    return !vertices.empty();
}

void CODBFeaturesParser::GenerateLineGeometry(const ODBLine& line, float layerHeight,
  std::vector<float>& vertices,
   std::vector<unsigned int>& indices)
{
    // Symbol 이름에서 선 두께 추출
    float width = 0.1f;  // 기본 두께
    char shape = 'r';
    ParseSymbolSize(line.symbolName, width, shape);
    
    // 선을 사각형으로 변환
    float dx = line.x2 - line.x1;
float dy = line.y2 - line.y1;
    float len = std::sqrt(dx * dx + dy * dy);
  
    if (len < 0.001f)
  return;
 
    float nx = -dy / len * width / 2.0f;
    float ny = dx / len * width / 2.0f;
    
unsigned int baseIdx = static_cast<unsigned int>(vertices.size() / 3);
    
    // PCB 중심 이동 (100x80mm PCB를 원점 기준으로)
 const float PCB_CENTER_X = 50.0f;
    const float PCB_CENTER_Z = 40.0f;
    
    // 4개 정점 추가 - ODB++ (X,Y) → OpenGL (X-centerX, layerHeight, Y-centerZ)
    vertices.push_back(line.x1 + nx - PCB_CENTER_X); 
    vertices.push_back(layerHeight); 
    vertices.push_back(line.y1 + ny - PCB_CENTER_Z);
    
    vertices.push_back(line.x1 - nx - PCB_CENTER_X); 
    vertices.push_back(layerHeight); 
    vertices.push_back(line.y1 - ny - PCB_CENTER_Z);
    
    vertices.push_back(line.x2 - nx - PCB_CENTER_X); 
    vertices.push_back(layerHeight); 
    vertices.push_back(line.y2 - ny - PCB_CENTER_Z);
    
    vertices.push_back(line.x2 + nx - PCB_CENTER_X); 
    vertices.push_back(layerHeight); 
    vertices.push_back(line.y2 + ny - PCB_CENTER_Z);
  
    // 2개 삼각형
    indices.push_back(baseIdx + 0);
    indices.push_back(baseIdx + 1);
indices.push_back(baseIdx + 2);
    
    indices.push_back(baseIdx + 0);
    indices.push_back(baseIdx + 2);
    indices.push_back(baseIdx + 3);
}

void CODBFeaturesParser::GeneratePadGeometry(const ODBPad& pad, float layerHeight,
       std::vector<float>& vertices,
      std::vector<unsigned int>& indices)
{
  // Symbol 이름에서 크기와 형태 추출
    float size = 0.5f;  // 기본 크기
    char shape = 'r';   // r=round, s=square
 ParseSymbolSize(pad.symbolName, size, shape);
    
    std::vector<float> points;
  
    if (shape == 'r')  // 원형 패드
    {
      CreateCirclePolygon(pad.x, pad.y, size, 16, points);
    }
    else if (shape == 's')  // 사각형 패드
    {
        CreateRectanglePolygon(pad.x, pad.y, size, size, points);
    }
    else  // 기본: 원형
    {
    CreateCirclePolygon(pad.x, pad.y, size, 16, points);
  }
    
 // 폴리곤을 3D 메시로 변환
 if (points.size() < 6)
        return;
  
    unsigned int baseIdx = static_cast<unsigned int>(vertices.size() / 3);
    
    // PCB 중심 이동
    const float PCB_CENTER_X = 50.0f;
    const float PCB_CENTER_Z = 40.0f;
    
    // 정점 추가 - ODB++ (X,Y) → OpenGL (X-centerX, layerHeight, Y-centerZ)
    for (size_t i = 0; i < points.size(); i += 2)
    {
        vertices.push_back(points[i] - PCB_CENTER_X);          // X (중심 이동)
        vertices.push_back(layerHeight);         // Y = 레이어 높이
   vertices.push_back(points[i + 1] - PCB_CENTER_Z);      // Z = ODB++ Y (중심 이동)
    }
    
    // Fan triangulation
    int numPoints = static_cast<int>(points.size() / 2);
    for (int i = 1; i < numPoints - 1; i++)
    {
indices.push_back(baseIdx);
    indices.push_back(baseIdx + i);
 indices.push_back(baseIdx + i + 1);
    }
}

void CODBFeaturesParser::GenerateArcGeometry(const ODBArc& arc, float layerHeight,
  std::vector<float>& vertices,
               std::vector<unsigned int>& indices)
{
    // Arc를 직선 세그먼트로 근사
    float width = 0.1f;
    char shape = 'r';
    ParseSymbolSize(arc.symbolName, width, shape);
    
    // 반지름 계산
    float dx = arc.xStart - arc.xCenter;
    float dy = arc.yStart - arc.yCenter;
    float radius = std::sqrt(dx * dx + dy * dy);
    
    // 시작 각도와 끝 각도 계산
  float startAngle = std::atan2(arc.yStart - arc.yCenter, arc.xStart - arc.xCenter);
    float endAngle = std::atan2(arc.yEnd - arc.yCenter, arc.xEnd - arc.xCenter);
    
    // Arc 세그먼트 수
    int segments = 16;
    float angleStep = (endAngle - startAngle) / segments;
    
    if (!arc.clockwise)
        angleStep = -angleStep;
    
    // Arc를 선분들로 근사
    float prevX = arc.xStart;
    float prevY = arc.yStart;
    
    for (int i = 1; i <= segments; i++)
    {
        float angle = startAngle + angleStep * i;
        float x = arc.xCenter + radius * std::cos(angle);
 float y = arc.yCenter + radius * std::sin(angle);
        
        // 각 세그먼트를 선으로 그리기
        ODBLine segment;
        segment.x1 = prevX;
        segment.y1 = prevY;
        segment.x2 = x;
        segment.y2 = y;
        segment.symbolName = arc.symbolName;
        
        GenerateLineGeometry(segment, layerHeight, vertices, indices);
        
   prevX = x;
        prevY = y;
    }
}

void CODBFeaturesParser::GenerateSurfaceGeometry(const ODBSurface& surface, float layerHeight,
    std::vector<float>& vertices,
 std::vector<unsigned int>& indices)
{
    // PCB 중심
    const float PCB_CENTER_X = 50.0f;
    const float PCB_CENTER_Z = 40.0f;
    
    // 각 island를 폴리곤으로 변환
    for (const auto& island : surface.islands)
    {
      if (island.points.size() < 6)  // 최소 3개 정점 필요
    continue;
  
 unsigned int baseIdx = static_cast<unsigned int>(vertices.size() / 3);
  
     // 정점 추가 - ODB++ (X,Y) → OpenGL (X-centerX, layerHeight, Y-centerZ)
   for (size_t i = 0; i < island.points.size(); i += 2)
        {
 vertices.push_back(island.points[i] - PCB_CENTER_X);    // X (중심 이동)
     vertices.push_back(layerHeight);          // Y = 레이어 높이
  vertices.push_back(island.points[i + 1] - PCB_CENTER_Z);  // Z = ODB++ Y (중심 이동)
        }
        
     // Fan triangulation (중심점 기준)
 int numPoints = static_cast<int>(island.points.size() / 2);
    for (int i = 1; i < numPoints - 1; i++)
   {
  indices.push_back(baseIdx);
 indices.push_back(baseIdx + i);
indices.push_back(baseIdx + i + 1);
    }
}
}

// 유틸리티 함수들

std::vector<std::wstring> CODBFeaturesParser::SplitString(const std::wstring& str, wchar_t delimiter)
{
    std::vector<std::wstring> tokens;
    std::wstringstream ss(str);
    std::wstring token;
  
    while (std::getline(ss, token, delimiter))
    {
        token = TrimString(token);
      if (!token.empty())
        {
            tokens.push_back(token);
      }
    }
    
    return tokens;
}

std::wstring CODBFeaturesParser::TrimString(const std::wstring& str)
{
    size_t first = str.find_first_not_of(L" \t\r\n");
    if (first == std::wstring::npos)
  return L"";
    
    size_t last = str.find_last_not_of(L" \t\r\n");
    return str.substr(first, (last - first + 1));
}

float CODBFeaturesParser::ParseFloat(const std::wstring& str)
{
    try
    {
      return std::stof(str);
    }
    catch (...)
    {
     return 0.0f;
    }
}

ODBPolarity CODBFeaturesParser::ParsePolarity(const std::wstring& str)
{
    std::wstring upper = str;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::towupper);
    
    if (upper == L"N" || upper == L"NEGATIVE")
        return ODBPolarity::NEGATIVE;

    return ODBPolarity::POSITIVE;
}

void CODBFeaturesParser::CreateCirclePolygon(float centerX, float centerY, float radius,
  int segments, std::vector<float>& points)
{
    points.clear();
    
    for (int i = 0; i < segments; i++)
    {
        float angle = 2.0f * static_cast<float>(M_PI) * i / segments;
   float x = centerX + radius * std::cos(angle);
  float y = centerY + radius * std::sin(angle);
    
        points.push_back(x);
     points.push_back(y);
    }
}

void CODBFeaturesParser::CreateRectanglePolygon(float centerX, float centerY,
        float width, float height,
             std::vector<float>& points)
{
    points.clear();
    
    float halfW = width / 2.0f;
    float halfH = height / 2.0f;
    
    points.push_back(centerX - halfW);
    points.push_back(centerY - halfH);
    
    points.push_back(centerX + halfW);
    points.push_back(centerY - halfH);
    
    points.push_back(centerX + halfW);
    points.push_back(centerY + halfH);
    
points.push_back(centerX - halfW);
    points.push_back(centerY + halfH);
}

bool CODBFeaturesParser::ParseSymbolSize(const std::string& symbolName,
  float& size, char& shape)
{
    // Symbol 이름 형식: r50 (round, 50 mils), s100 (square, 100 mils)
    if (symbolName.empty())
        return false;
    
    shape = symbolName[0];  // r, s, etc.
    
    try
    {
        // 숫자 부분 추출
    std::string sizeStr = symbolName.substr(1);
        int sizeInMils = std::stoi(sizeStr);
        
      // mils를 mm로 변환 (1 mil = 0.0254 mm)
        size = sizeInMils * 0.0254f / 1000.0f;
    
     return true;
    }
    catch (...)
    {
        return false;
    }
}

BOOL CODBFeaturesParser::ParseSymbols(const CString& symbolsPath,
              std::map<std::string, std::string>& symbols)
{
    // Symbol 정의 파일 파싱 (향후 구현)
    // symbols 디렉토리의 각 파일을 파싱하여 symbol 정의 저장
    return TRUE;
}
