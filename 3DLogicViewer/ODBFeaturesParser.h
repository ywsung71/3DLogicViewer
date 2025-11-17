#pragma once

#include <string>
#include <vector>
#include <map>

// Feature 타입 열거형
enum class ODBFeatureType
{
    UNKNOWN,
    LINE,       // 선
    PAD,        // 패드
    ARC,        // 아크
    SURFACE,    // 서페이스/폴리곤
    TEXT        // 텍스트
};

// Polarity (극성)
enum class ODBPolarity
{
    POSITIVE,   // 양극성 (구리 추가)
    NEGATIVE    // 음극성 (구리 제거)
};

// 기본 Feature 구조체
struct ODBFeature
{
    ODBFeatureType type;
    ODBPolarity polarity;
    std::string symbolName;  // Aperture/Symbol 이름
    std::map<std::string, std::string> attributes;
};

// LINE Feature
struct ODBLine : public ODBFeature
{
    float x1, y1;  // 시작점
    float x2, y2;  // 끝점
};

// PAD Feature
struct ODBPad : public ODBFeature
{
    float x, y;        // 위치
    float angle;       // 회전 각도
    bool mirror;   // 미러링 여부
};

// ARC Feature
struct ODBArc : public ODBFeature
{
    float xStart, yStart;  // 시작점
    float xEnd, yEnd;          // 끝점
    float xCenter, yCenter;    // 중심점
    bool clockwise;  // 시계방향 여부
};

// SURFACE Feature (폴리곤)
struct ODBSurface : public ODBFeature
{
    struct Island
    {
        std::vector<float> points;  // x,y,x,y... 형태
  bool isHole;   // 홀 여부
    };
    
    std::vector<Island> islands;
};

// TEXT Feature
struct ODBText : public ODBFeature
{
    float x, y;
    std::string font;
    bool mirror;
  std::string text;
};

// Features 파서 결과
struct ODBFeaturesData
{
    std::vector<ODBLine> lines;
    std::vector<ODBPad> pads;
    std::vector<ODBArc> arcs;
    std::vector<ODBSurface> surfaces;
    std::vector<ODBText> texts;
    
    // 3D 렌더링용 통합 지오메트리
    std::vector<float> vertices;     // x,y,z 좌표
    std::vector<unsigned int> indices;
};

// Features 파서 클래스
class CODBFeaturesParser
{
public:
    CODBFeaturesParser();
  virtual ~CODBFeaturesParser();
    
    // Features 파일 파싱
 BOOL ParseFeatures(const CString& featuresFilePath,
ODBFeaturesData& featuresData);
    
// Symbol/Aperture 정의 파일 파싱
    BOOL ParseSymbols(const CString& symbolsPath,
   std::map<std::string, std::string>& symbols);
    
    // 3D 지오메트리 생성
    BOOL GenerateGeometry(const ODBFeaturesData& features,
        std::vector<float>& vertices,
         std::vector<unsigned int>& indices,
              float layerHeight = 0.0f);
    
    // 에러 메시지
  CString GetLastError() const { return m_lastError; }
    
    // 통계 정보
    int GetLineCount() const { return m_lineCount; }
    int GetPadCount() const { return m_padCount; }
    int GetArcCount() const { return m_arcCount; }
    int GetSurfaceCount() const { return m_surfaceCount; }
    
private:
    CString m_lastError;
    int m_lineCount;
    int m_padCount;
    int m_arcCount;
    int m_surfaceCount;
    
    // Symbol 정의 맵
    std::map<std::string, std::string> m_symbolDefs;
    
    // 파싱 헬퍼 함수
    bool ParseLine(const std::wstring& line, ODBFeaturesData& data);
    bool ParsePadFeature(const std::wstring& line, ODBFeaturesData& data);
    bool ParseArcFeature(const std::wstring& line, ODBFeaturesData& data);
    bool ParseSurfaceFeature(const std::wstring& line, 
     std::wifstream& file,
           ODBFeaturesData& data);
    bool ParseTextFeature(const std::wstring& line, ODBFeaturesData& data);
    
    // 지오메트리 생성 헬퍼
    void GenerateLineGeometry(const ODBLine& line, float layerHeight,
        std::vector<float>& vertices,
   std::vector<unsigned int>& indices);
    
    void GeneratePadGeometry(const ODBPad& pad, float layerHeight,
        std::vector<float>& vertices,
            std::vector<unsigned int>& indices);
    
    void GenerateArcGeometry(const ODBArc& arc, float layerHeight,
std::vector<float>& vertices,
      std::vector<unsigned int>& indices);
    
    void GenerateSurfaceGeometry(const ODBSurface& surface, float layerHeight,
        std::vector<float>& vertices,
   std::vector<unsigned int>& indices);
    
    // 유틸리티 함수
    std::vector<std::wstring> SplitString(const std::wstring& str, 
     wchar_t delimiter = L' ');
    std::wstring TrimString(const std::wstring& str);
    float ParseFloat(const std::wstring& str);
    ODBPolarity ParsePolarity(const std::wstring& str);
    
    // 원형 패드를 폴리곤으로 변환
    void CreateCirclePolygon(float centerX, float centerY, float radius,
  int segments, std::vector<float>& points);
    
 // 사각형 패드를 폴리곤으로 변환
    void CreateRectanglePolygon(float centerX, float centerY,
               float width, float height,
    std::vector<float>& points);
    
    // Symbol 이름에서 크기 정보 추출 (예: r50 -> 반지름 0.5mm)
    bool ParseSymbolSize(const std::string& symbolName,
       float& size, char& shape);
};
