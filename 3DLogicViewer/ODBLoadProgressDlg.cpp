#include "pch.h"
#include "ODBLoadProgressDlg.h"
#include "ODBLoader.h"
#include "afxdialogex.h"

IMPLEMENT_DYNAMIC(CODBLoadProgressDlg, CDialogEx)

// 사용자 정의 메시지
const UINT CODBLoadProgressDlg::WM_LOAD_COMPLETE = WM_USER + 100;

// 로딩 스레드 파라미터
struct LoadThreadParam
{
    CString odbPath;
    CODBLoadProgressDlg* pDialog;
    CODBLoader* pLoader;
    bool bSuccess;
    CString errorMessage;
};

CODBLoadProgressDlg::CODBLoadProgressDlg(CWnd* pParent)
    : CDialogEx(IDD_PROGRESS_LOAD, pParent)
, m_pLoadThread(nullptr)
    , m_bCancelled(false)
    , m_bLoadSuccess(false)
{
}

CODBLoadProgressDlg::~CODBLoadProgressDlg()
{
    if (m_pLoadThread != nullptr)
    {
        // 스레드 종료 대기
        DWORD exitCode = 0;
        if (::GetExitCodeThread(m_pLoadThread->m_hThread, &exitCode))
     {
            if (exitCode == STILL_ACTIVE)
 {
       m_bCancelled = true;
     ::WaitForSingleObject(m_pLoadThread->m_hThread, 3000);
     }
        }
  
        delete m_pLoadThread;
   m_pLoadThread = nullptr;
    }
}

void CODBLoadProgressDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_PROGRESS_LOAD, m_progressCtrl);
    DDX_Control(pDX, IDC_STATIC_MESSAGE, m_staticMessage);
    DDX_Control(pDX, IDCANCEL, m_btnCancel);
}

BEGIN_MESSAGE_MAP(CODBLoadProgressDlg, CDialogEx)
    ON_BN_CLICKED(IDCANCEL, &CODBLoadProgressDlg::OnBnClickedCancel)
    ON_WM_CLOSE()
    ON_MESSAGE(WM_LOAD_COMPLETE, &CODBLoadProgressDlg::OnLoadComplete)
END_MESSAGE_MAP()

BOOL CODBLoadProgressDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    // 프로그레스 바 초기화
    m_progressCtrl.SetRange(0, 100);
    m_progressCtrl.SetPos(0);
    
    // 초기 메시지
    m_staticMessage.SetWindowText(_T("ODB++ 파일 로딩 준비 중..."));
    
    // 센터링
    CenterWindow();
    
    return TRUE;
}

void CODBLoadProgressDlg::StartLoading(const CString& odbPath)
{
    m_odbPath = odbPath;
m_bCancelled = false;
    m_bLoadSuccess = false;
    m_errorMessage.Empty();
    
    // 스레드 파라미터 생성
    LoadThreadParam* pParam = new LoadThreadParam;
    pParam->odbPath = odbPath;
    pParam->pDialog = this;
    pParam->pLoader = new CODBLoader;
    pParam->bSuccess = false;
    
    // 로딩 스레드 시작
    m_pLoadThread = AfxBeginThread(LoadThreadProc, pParam, 
      THREAD_PRIORITY_NORMAL, 0, CREATE_SUSPENDED);
    
    if (m_pLoadThread != nullptr)
 {
        m_pLoadThread->m_bAutoDelete = FALSE;
        m_pLoadThread->ResumeThread();
    }
    else
  {
        delete pParam->pLoader;
        delete pParam;
        AfxMessageBox(_T("로딩 스레드 생성 실패!"));
    }
}

UINT CODBLoadProgressDlg::LoadThreadProc(LPVOID pParam)
{
    LoadThreadParam* pData = static_cast<LoadThreadParam*>(pParam);
    CODBLoadProgressDlg* pDlg = pData->pDialog;
    CODBLoader* pLoader = pData->pLoader;
    
    try
    {
   // 1단계: 디렉토리 검증 (10%)
   pDlg->OnProgress(5, _T("디렉토리 구조 확인 중..."));
 
        if (pDlg->IsCancelled())
        {
 delete pLoader;
       delete pData;
  return 0;
        }
        
      // 2단계: Matrix 파일 로드 (20%)
        pDlg->OnProgress(10, _T("Matrix 파일 로딩 중..."));
        
        // 3단계: Steps 로드 (30%)
        pDlg->OnProgress(20, _T("Steps 디렉토리 파싱 중..."));
        
  if (pDlg->IsCancelled())
      {
       delete pLoader;
            delete pData;
 return 0;
   }
        
     // 4단계: 실제 ODB++ 로드 (50%)
      pDlg->OnProgress(30, _T("ODB++ 데이터 로딩 중..."));
        
        BOOL result = pLoader->LoadODBDirectory(pData->odbPath);
     
        if (!result)
        {
            pData->errorMessage = pLoader->GetLastError();
     if (pData->errorMessage.IsEmpty())
                pData->errorMessage = _T("알 수 없는 오류가 발생했습니다.");
            pData->bSuccess = false;
      }
        else
        {
          // 5단계: Features 파싱 (70%)
            const auto& steps = pLoader->GetSteps();
            if (!steps.empty())
  {
      int layerCount = static_cast<int>(steps[0].layers.size());

      for (int i = 0; i < layerCount; i++)
   {
        if (pDlg->IsCancelled())
         {
      delete pLoader;
       delete pData;
             return 0;
   }
           
       int progress = 50 + (30 * i / layerCount);
          CString msg;
              msg.Format(_T("레이어 파싱 중... (%d/%d)"), i + 1, layerCount);
      pDlg->OnProgress(progress, msg);
          
         // 짧은 지연 (진행률 표시 목적)
       Sleep(50);
                }
    }
         
     // 6단계: 지오메트리 생성 (90%)
            pDlg->OnProgress(80, _T("3D 지오메트리 생성 중..."));
            Sleep(200);
            
 // 7단계: 완료 (100%)
          pDlg->OnProgress(95, _T("로딩 완료!"));
       Sleep(100);
            
            pData->bSuccess = true;
        }
   
        // 완료 통지
      pDlg->OnProgress(100, pData->bSuccess ? 
    _T("로딩 성공!") : _T("로딩 실패!"));
   
        // pLoader는 다이얼로그에서 관리
        pData->pLoader = pLoader;
    }
    catch (...)
    {
   pData->bSuccess = false;
  pData->errorMessage = _T("예외 발생: 로딩 중 오류");
        delete pLoader;
      pData->pLoader = nullptr;
    }
    
    // 메인 스레드에 완료 통지
    ::PostMessage(pDlg->GetSafeHwnd(), WM_LOAD_COMPLETE, 
        (WPARAM)pData->bSuccess, (LPARAM)pData);
    
    return 0;
}

void CODBLoadProgressDlg::OnProgress(int percent, const CString& message)
{
    CSingleLock lock(&m_csProgress, TRUE);
    
    // UI 스레드에서만 컨트롤 업데이트
 if (GetSafeHwnd() != NULL)
    {
        m_progressCtrl.SetPos(percent);
        m_staticMessage.SetWindowText(message);
    
        // 메시지 펌프 처리
        MSG msg;
   while (::PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
        {
     ::TranslateMessage(&msg);
      ::DispatchMessage(&msg);
}
  }
}

bool CODBLoadProgressDlg::IsCancelled()
{
    CSingleLock lock(&m_csProgress, TRUE);
return m_bCancelled;
}

void CODBLoadProgressDlg::OnBnClickedCancel()
{
    if (AfxMessageBox(_T("로딩을 취소하시겠습니까?"), 
        MB_YESNO | MB_ICONQUESTION) == IDYES)
    {
  m_bCancelled = true;
        m_staticMessage.SetWindowText(_T("로딩 취소 중..."));
        m_btnCancel.EnableWindow(FALSE);
    }
}

void CODBLoadProgressDlg::OnClose()
{
    // X 버튼 클릭 시 취소 확인
    OnBnClickedCancel();
}

LRESULT CODBLoadProgressDlg::OnLoadComplete(WPARAM wParam, LPARAM lParam)
{
    LoadThreadParam* pData = reinterpret_cast<LoadThreadParam*>(lParam);
 
    m_bLoadSuccess = pData->bSuccess;
    m_errorMessage = pData->errorMessage;
    
    // pLoader를 멤버로 저장 (다이얼로그 호출자가 사용)
    if (pData->bSuccess && pData->pLoader != nullptr)
    {
        // 다이얼로그 닫기 전에 pLoader를 전달받을 방법 필요
        // 여기서는 정적 변수 또는 외부 포인터 사용
    }
 else
    {
   delete pData->pLoader;
    }
    
    delete pData;
    
    // 다이얼로그 종료
    CDialogEx::OnOK();
    
    return 0;
}
