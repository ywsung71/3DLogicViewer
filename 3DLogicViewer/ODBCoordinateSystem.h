#pragma once

#include <string>

// ODB++ 좌표계 정보 구조체
struct ODBCoordinateSystem
{
    // 단위 시스템
    enum class Units
    {
        MM,        // 밀리미터 (기본)
        INCH,      // 인치
        MIL        // 밀 (1/1000 인치)
    };
    
    // 원점 위치 (Datum)
    float xDatum;  // X축 원점
    float yDatum;  // Y축 원점
    
    // PCB 크기
    float xSize;   // 폭 (width)
    float ySize;   // 높이 (height)
    
    // 단위
    Units units;
    
    // 프로파일 이름
    std::string profileName;
    
    // 생성자
    ODBCoordinateSystem()
        : xDatum(0.0f)
        , yDatum(0.0f)
        , xSize(100.0f)
        , ySize(80.0f)
        , units(Units::MM)
        , profileName("pcb_profile")
    {
    }
    
    // PCB 중심점 계산
    float GetCenterX() const
    {
        return xDatum + (xSize / 2.0f);
    }
    
    float GetCenterY() const
    {
        return yDatum + (ySize / 2.0f);
    }
    
    // 단위 변환 계수
    static float GetUnitScale(Units unit)
    {
        switch (unit)
        {
        case Units::MM:
            return 1.0f;
        case Units::INCH:
            return 25.4f;  // 1 inch = 25.4 mm
        case Units::MIL:
            return 0.0254f;  // 1 mil = 0.0254 mm
        default:
            return 1.0f;
        }
    }
    
    // ODB++ 좌표 → OpenGL 좌표 변환
    void TransformToOpenGL(float odbX, float odbY, float& glX, float& glY, float& glZ, float layerHeight) const
    {
        // ODB++ 좌표를 MM로 정규화
        float scale = GetUnitScale(units);
        float normalizedX = odbX * scale;
        float normalizedY = odbY * scale;
        
        // PCB 중심을 OpenGL 원점으로 이동
        float centerX = GetCenterX();
        float centerY = GetCenterY();
        
        glX = normalizedX - centerX;   // X는 그대로
        glY = layerHeight;              // Y = 레이어 높이
        glZ = normalizedY - centerY;   // Z = ODB++ Y (중심 이동)
    }
    
    // OpenGL 좌표 → ODB++ 좌표 역변환
    void TransformFromOpenGL(float glX, float glY, float glZ, float& odbX, float& odbY) const
    {
        float centerX = GetCenterX();
        float centerY = GetCenterY();
        
        float normalizedX = glX + centerX;
        float normalizedY = glZ + centerY;
        
        float scale = GetUnitScale(units);
        odbX = normalizedX / scale;
        odbY = normalizedY / scale;
    }
    
    // 단위 문자열 변환
    static Units ParseUnits(const std::string& unitStr)
    {
        if (unitStr == "MM" || unitStr == "mm")
            return Units::MM;
        else if (unitStr == "INCH" || unitStr == "inch")
            return Units::INCH;
        else if (unitStr == "MIL" || unitStr == "mil")
            return Units::MIL;
        else
            return Units::MM;  // 기본값
    }
    
    static std::string UnitsToString(Units unit)
    {
        switch (unit)
        {
        case Units::MM:
            return "MM";
        case Units::INCH:
            return "INCH";
        case Units::MIL:
            return "MIL";
        default:
            return "MM";
        }
    }
};
