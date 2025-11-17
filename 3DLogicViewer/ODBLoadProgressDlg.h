#pragma once

#include "afxdialogex.h"
#include "resource.h"

// ODB++ 로딩 프로그레스 콜백 인터페이스
class IODBLoadProgressCallback
{
public:
    virtual ~IODBLoadProgressCallback() {}
    
    // 진행률 업데이트 (0-100)
    virtual void OnProgress(int percent, const CString& message) = 0;
 
    // 완료 여부 확인
 virtual bool IsCancelled() = 0;
};

// 프로그레스 다이얼로그
class CODBLoadProgressDlg : public CDialogEx, public IODBLoadProgressCallback
{
    DECLARE_DYNAMIC(CODBLoadProgressDlg)

public:
    CODBLoadProgressDlg(CWnd* pParent = nullptr);
    virtual ~CODBLoadProgressDlg();

    enum { IDD = IDD_PROGRESS_LOAD };

    // IODBLoadProgressCallback 구현
    virtual void OnProgress(int percent, const CString& message) override;
    virtual bool IsCancelled() override;
    
  // 로딩 시작
    void StartLoading(const CString& odbPath);
    
    // 결과 확인
    bool IsLoadSuccessful() const { return m_bLoadSuccess; }
    const CString& GetErrorMessage() const { return m_errorMessage; }

protected:
    virtual void DoDataExchange(CDataExchange* pDX) override;
    virtual BOOL OnInitDialog() override;
    
    DECLARE_MESSAGE_MAP()

private:
    // 컨트롤
    CProgressCtrl m_progressCtrl;
    CStatic m_staticMessage;
    CButton m_btnCancel;
    
    // 로딩 스레드
    CWinThread* m_pLoadThread;
    static UINT LoadThreadProc(LPVOID pParam);
    
    // 상태
    CString m_odbPath;
    bool m_bCancelled;
    bool m_bLoadSuccess;
    CString m_errorMessage;
    
    // 크리티컬 섹션 (스레드 동기화)
    CCriticalSection m_csProgress;
    
    // 메시지 핸들러
    afx_msg void OnBnClickedCancel();
    afx_msg void OnClose();
    
public:
    // 로드 완료 통지 메시지
    static const UINT WM_LOAD_COMPLETE;
    afx_msg LRESULT OnLoadComplete(WPARAM wParam, LPARAM lParam);
};
