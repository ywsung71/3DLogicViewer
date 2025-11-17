#pragma once

#include <string>
#include <vector>
#include <map>

// 컴포넌트 핀 정보
struct ODBPin
{
    std::string pinNumber;    // 핀 번호
    float x;                  // X 좌표
    float y;   // Y 좌표
    std::string netName;      // 연결된 넷 이름
};

// 컴포넌트 정보
struct ODBComponent
{
    std::string compNum;              // 컴포넌트 번호 (예: U1, R1, C5)
    std::string packageName;          // 패키지 이름 (예: SOT23, QFN48)
    std::string partNumber;           // 부품 번호
    std::string value;     // 값 (저항값, 캐패시터 용량 등)
    std::string mountType;            // 실장 타입 (SMT, THT)
    
    // 배치 정보
    bool isTopSide;  // 상단/하단 면
    float x;         // X 좌표
    float y;         // Y 좌표
    float rotation;// 회전 각도 (도)
    bool isMirrored;    // 미러링 여부
    
    // 핀 정보
  std::vector<ODBPin> pins;
    
    // 추가 속성
  std::map<std::string, std::string> properties;
};

// 컴포넌트 파서 클래스
class CODBComponentParser
{
public:
    CODBComponentParser();
    virtual ~CODBComponentParser();
    
    // 컴포넌트 파일 파싱
    BOOL ParseComponents(const CString& componentsFilePath, 
      std::vector<ODBComponent>& components);
    
    // 넷리스트 파일 파싱 (핀-넷 연결 정보)
    BOOL ParseNetlist(const CString& netlistFilePath,
       std::vector<ODBComponent>& components);
    
    // EDA 데이터 파싱
    BOOL ParseEDAData(const CString& edaDataPath,
               std::vector<ODBComponent>& components);
    
 // 에러 메시지
    CString GetLastError() const { return m_lastError; }
    
private:
    CString m_lastError;
  
    // 파싱 헬퍼 함수
    bool ParseComponentBlock(const std::wstring& line,
 std::wifstream& file,
        ODBComponent& component);
    
    bool ParseProperty(const std::wstring& line,
        ODBComponent& component);
    
    bool ParsePlacement(const std::wstring& line,
      ODBComponent& component);
    
    bool ParsePin(const std::wstring& line,
   ODBComponent& component);
    
    // 문자열 파싱 유틸리티
    std::vector<std::wstring> SplitString(const std::wstring& str, 
             wchar_t delimiter = L' ');
    
std::wstring TrimString(const std::wstring& str);
    
    float ParseFloat(const std::wstring& str);
    
    bool StringToBool(const std::wstring& str);
};
