#include "pch.h"
#include "ODBComponentParser.h"
#include <fstream>
#include <sstream>
#include <algorithm>

CODBComponentParser::CODBComponentParser()
{
}

CODBComponentParser::~CODBComponentParser()
{
}

BOOL CODBComponentParser::ParseComponents(const CString& componentsFilePath,
             std::vector<ODBComponent>& components)
{
    m_lastError.Empty();
    components.clear();
    
    // 파일 존재 확인
    if (GetFileAttributes(componentsFilePath) == INVALID_FILE_ATTRIBUTES)
    {
        m_lastError = _T("컴포넌트 파일을 찾을 수 없습니다: ") + componentsFilePath;
        return FALSE;
    }
    
    // UTF-8 또는 ASCII 파일 열기
    std::wifstream file((LPCTSTR)componentsFilePath);
    if (!file.is_open())
    {
        m_lastError = _T("컴포넌트 파일을 열 수 없습니다");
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
    
        // CMP로 시작하는 컴포넌트 블록 찾기
        if (line.substr(0, 3) == L"CMP")
   {
  ODBComponent component;
    
 if (ParseComponentBlock(line, file, component))
            {
  components.push_back(component);
    }
    else
            {
         // 파싱 실패해도 계속 진행
         m_lastError.AppendFormat(_T("경고: %d번 줄 컴포넌트 파싱 실패\n"), lineNum);
            }
        }
 }
    
    file.close();
    
    if (components.empty())
    {
  m_lastError = _T("컴포넌트를 찾을 수 없습니다");
        return FALSE;
    }
    
    m_lastError.Empty();
    return TRUE;
}

bool CODBComponentParser::ParseComponentBlock(const std::wstring& firstLine,
           std::wifstream& file,
ODBComponent& component)
{
    // CMP 라인에서 컴포넌트 번호 추출
 // 형식: CMP [comp_num]
    auto tokens = SplitString(firstLine);
    if (tokens.size() >= 2)
    {
        component.compNum = std::string(tokens[1].begin(), tokens[1].end());
    }
    
 // 기본값 설정
    component.isTopSide = true;
    component.x = 0.0f;
    component.y = 0.0f;
    component.rotation = 0.0f;
    component.isMirrored = false;
    
    // ECMP가 나올 때까지 라인 파싱
    std::wstring line;
    while (std::getline(file, line))
    {
line = TrimString(line);
   
        if (line.empty() || line[0] == L'#')
            continue;
    
        // ECMP: 컴포넌트 블록 종료
        if (line == L"ECMP")
      break;
        
        // PKG: 패키지 이름
        if (line.substr(0, 3) == L"PKG")
      {
 auto tokens = SplitString(line);
          if (tokens.size() >= 2)
            {
        component.packageName = std::string(tokens[1].begin(), tokens[1].end());
      }
        }
        // PRP: 속성
    else if (line.substr(0, 3) == L"PRP")
  {
            ParseProperty(line, component);
    }
        // TOP: 상단 배치
        else if (line.substr(0, 3) == L"TOP")
        {
    component.isTopSide = true;
     ParsePlacement(line, component);
        }
        // BOT: 하단 배치
        else if (line.substr(0, 3) == L"BOT")
    {
         component.isTopSide = false;
     ParsePlacement(line, component);
        }
     // TOPP: 상단 핀
   else if (line.substr(0, 4) == L"TOPP")
        {
            ParsePin(line, component);
        }
  // BOTP: 하단 핀
        else if (line.substr(0, 4) == L"BOTP")
        {
       ParsePin(line, component);
        }
    }
  
    return !component.compNum.empty();
}

bool CODBComponentParser::ParseProperty(const std::wstring& line,
          ODBComponent& component)
{
    // 형식: PRP [property_name] [property_value]
    auto tokens = SplitString(line);
    
    if (tokens.size() < 3)
        return false;
    
    std::string propName(tokens[1].begin(), tokens[1].end());
    std::string propValue;
    
    // 나머지 토큰들을 공백으로 연결 (값에 공백이 있을 수 있음)
    for (size_t i = 2; i < tokens.size(); i++)
    {
      if (i > 2)
            propValue += " ";
     propValue += std::string(tokens[i].begin(), tokens[i].end());
    }
    
    // 표준 속성 매핑
    if (propName == ".comp_part_number")
    {
        component.partNumber = propValue;
    }
    else if (propName == ".comp_value")
    {
   component.value = propValue;
    }
    else if (propName == ".comp_mount_type")
    {
        component.mountType = propValue;
    }
    else
    {
        // 기타 속성은 맵에 저장
        component.properties[propName] = propValue;
    }
    
    return true;
}

bool CODBComponentParser::ParsePlacement(const std::wstring& line,
     ODBComponent& component)
{
    // 형식: TOP/BOT [x] [y] [rotation] [mirror]
    auto tokens = SplitString(line);
    
    if (tokens.size() >= 4)
    {
      component.x = ParseFloat(tokens[1]);
  component.y = ParseFloat(tokens[2]);
        component.rotation = ParseFloat(tokens[3]);
        
 if (tokens.size() >= 5)
        {
 component.isMirrored = StringToBool(tokens[4]);
  }
    }
    
    return true;
}

bool CODBComponentParser::ParsePin(const std::wstring& line,
            ODBComponent& component)
{
    // 형식: TOPP/BOTP [pin_num] [x] [y]
    auto tokens = SplitString(line);
    
    if (tokens.size() >= 4)
    {
 ODBPin pin;
        pin.pinNumber = std::string(tokens[1].begin(), tokens[1].end());
        pin.x = ParseFloat(tokens[2]);
 pin.y = ParseFloat(tokens[3]);
        
        component.pins.push_back(pin);
    }
    
    return true;
}

BOOL CODBComponentParser::ParseNetlist(const CString& netlistFilePath,
           std::vector<ODBComponent>& components)
{
    // 파일 존재 확인
    if (GetFileAttributes(netlistFilePath) == INVALID_FILE_ATTRIBUTES)
    {
    m_lastError = _T("넷리스트 파일을 찾을 수 없습니다: ") + netlistFilePath;
        return FALSE;
  }
    
    std::wifstream file((LPCTSTR)netlistFilePath);
    if (!file.is_open())
    {
        m_lastError = _T("넷리스트 파일을 열 수 없습니다");
        return FALSE;
    }
    
    std::wstring line;
    std::string currentNet;
    
    while (std::getline(file, line))
    {
        line = TrimString(line);
      
        if (line.empty() || line[0] == L'#')
 continue;
        
      // $로 시작: 넷 이름
        if (line[0] == L'$')
  {
            if (line.length() > 1)
      {
       // 넷 시작
           currentNet = std::string(line.begin() + 1, line.end());
            }
            else
            {
              // 넷 종료
          currentNet.clear();
}
  }
        // C로 시작: 컴포넌트 연결
        else if (line[0] == L'C' && !currentNet.empty())
    {
          // 형식: C [comp_num] [pin_num]
     auto tokens = SplitString(line);
 
            if (tokens.size() >= 3)
            {
                std::string compNum(tokens[1].begin(), tokens[1].end());
    std::string pinNum(tokens[2].begin(), tokens[2].end());
       
       // 해당 컴포넌트 찾기
        for (auto& comp : components)
       {
      if (comp.compNum == compNum)
           {
            // 해당 핀 찾기
         for (auto& pin : comp.pins)
            {
   if (pin.pinNumber == pinNum)
       {
         pin.netName = currentNet;
       break;
    }
         }
         break;
       }
             }
            }
        }
    }

  file.close();
    return TRUE;
}

BOOL CODBComponentParser::ParseEDAData(const CString& edaDataPath,
        std::vector<ODBComponent>& components)
{
    // EDA 데이터 파싱 (향후 구현)
    // 추가적인 디자인 정보를 파싱할 수 있음
    return TRUE;
}

// 유틸리티 함수들

std::vector<std::wstring> CODBComponentParser::SplitString(const std::wstring& str, 
                      wchar_t delimiter)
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

std::wstring CODBComponentParser::TrimString(const std::wstring& str)
{
    size_t first = str.find_first_not_of(L" \t\r\n");
    if (first == std::wstring::npos)
        return L"";
    
    size_t last = str.find_last_not_of(L" \t\r\n");
    return str.substr(first, (last - first + 1));
}

float CODBComponentParser::ParseFloat(const std::wstring& str)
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

bool CODBComponentParser::StringToBool(const std::wstring& str)
{
    std::wstring upper = str;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::towupper);
    
    return (upper == L"YES" || upper == L"Y" || upper == L"1" || upper == L"TRUE");
}
