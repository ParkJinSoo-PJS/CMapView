// ChildView.cpp: CChildView 클래스의 구현
//

#include "pch.h"
#include "framework.h"
#include "CMapView.h"
#include "ChildView.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// CChildView

CChildView::CChildView()
{
    m_bImageLoaded = false;
    m_edgeFirstNode = -1;
    m_pathFirstNode = -1;
}

CChildView::~CChildView()
{
}

BEGIN_MESSAGE_MAP(CChildView, CWnd)
    ON_WM_CREATE()
    ON_WM_PAINT()
    ON_WM_LBUTTONDOWN()
END_MESSAGE_MAP()



// CChildView 메시지 처리기

BOOL CChildView::PreCreateWindow(CREATESTRUCT& cs)
{
    if (!CWnd::PreCreateWindow(cs))
        return FALSE;

    cs.dwExStyle |= WS_EX_CLIENTEDGE;
    cs.style &= ~WS_BORDER;
    cs.lpszClass = AfxRegisterWndClass(
        CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS,
        ::LoadCursor(nullptr, IDC_ARROW),
        reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1),
        nullptr);

    return TRUE;
}

// 창이 만들어질 때 호출 – 지도 이미지 로드
int CChildView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CWnd::OnCreate(lpCreateStruct) == -1)
        return -1;

    // 실행 중인 EXE 파일 경로에서 폴더만 추출
    TCHAR szExePath[MAX_PATH] = { 0 };
    ::GetModuleFileName(nullptr, szExePath, MAX_PATH);

    CString imagePath(szExePath);           // 전체 경로 → CString
    int pos = imagePath.ReverseFind(L'\\'); // 마지막 '\'
    if (pos != -1)
        imagePath = imagePath.Left(pos + 1);

    imagePath += L"학교지도.png";           // 같은 폴더에 있는 PNG

    HRESULT hr = m_imgMap.Load(imagePath);
    if (SUCCEEDED(hr))
    {
        m_bImageLoaded = true;
    }
    else
    {
        m_bImageLoaded = false;
        CString msg;
        msg.Format(L"학교지도.png 로드 실패\n경로: %s", (LPCWSTR)imagePath);
        AfxMessageBox(msg);
    }

    return 0;
}

// === 유틸 함수들 ===

// 노드 인덱스 i, j 사이 유클리드 거리
double CChildView::Distance(int i, int j) const
{
    if (i < 0 || j < 0 || i >= (int)m_nodes.size() || j >= (int)m_nodes.size())
        return 0.0;

    double dx = (double)m_nodes[i].x - (double)m_nodes[j].x;
    double dy = (double)m_nodes[i].y - (double)m_nodes[j].y;
    return std::sqrt(dx * dx + dy * dy);
}

// 클릭 위치 주변에서 가장 가까운 노드 찾기 (없으면 -1)
int CChildView::FindNearestNode(CPoint pt, double maxDist)
{
    int    nearestIndex = -1;
    double nearestDist = maxDist;

    for (int i = 0; i < (int)m_nodes.size(); ++i)
    {
        double dx = (double)m_nodes[i].x - pt.x;
        double dy = (double)m_nodes[i].y - pt.y;
        double d = std::sqrt(dx * dx + dy * dy);

        if (d < nearestDist)
        {
            nearestDist = d;
            nearestIndex = i;
        }
    }
    return nearestIndex;
}

// 그래프(엣지들)를 이용해서 startIndex ~ endIndex 최단 경로 계산
void CChildView::ComputeShortestPath(int startIndex, int endIndex)
{
    m_shortestPath.clear();

    int n = (int)m_nodes.size();
    if (n == 0 || m_edges.empty())
        return;

    constexpr double INF = std::numeric_limits<double>::infinity();

    std::vector<double> dist(n, INF);
    std::vector<int>    prev(n, -1);

    // 인접 리스트 만들기
    std::vector<std::vector<std::pair<int, double>>> adj(n);
    for (const auto& e : m_edges)
    {
        int u = e.first;
        int v = e.second;
        double w = Distance(u, v);

        adj[u].push_back({ v, w });
        adj[v].push_back({ u, w }); // 양방향
    }

    struct NodeQ
    {
        int    v;
        double d;
    };
    struct Cmp
    {
        bool operator()(const NodeQ& a, const NodeQ& b) const
        {
            return a.d > b.d; // 작은 d가 먼저 나오게 (min-heap)
        }
    };

    std::priority_queue<NodeQ, std::vector<NodeQ>, Cmp> pq;

    dist[startIndex] = 0.0;
    pq.push({ startIndex, 0.0 });

    while (!pq.empty())
    {
        NodeQ cur = pq.top();
        pq.pop();

        int v = cur.v;
        if (cur.d > dist[v])
            continue;

        if (v == endIndex)
            break;

        for (const auto& edge : adj[v])
        {
            int    u = edge.first;
            double w = edge.second;

            if (dist[u] > dist[v] + w)
            {
                dist[u] = dist[v] + w;
                prev[u] = v;
                pq.push({ u, dist[u] });
            }
        }
    }

    if (dist[endIndex] == INF)
    {
        AfxMessageBox(L"두 노드 사이에 경로가 없습니다.");
        return;
    }

    // endIndex에서 거꾸로 따라가면서 경로 복원
    for (int v = endIndex; v != -1; v = prev[v])
        m_shortestPath.push_back(v);

    std::reverse(m_shortestPath.begin(), m_shortestPath.end());
}


// === 그리기 ===

void CChildView::OnPaint()
{
    CPaintDC dc(this);

    // 배경 지도
    if (m_bImageLoaded)
    {
        m_imgMap.Draw(dc.m_hDC, 0, 0);
    }

    dc.SetBkMode(TRANSPARENT); // 텍스트 배경 투명하게

    // 먼저 모든 엣지(파란색) + 길이 텍스트 그리기
    int n = (int)m_nodes.size();
    if (!m_edges.empty())
    {
        CPen penEdge(PS_SOLID, 1, RGB(0, 0, 255)); // 파란 선
        CPen* pOldPen = dc.SelectObject(&penEdge);

        for (const auto& e : m_edges)
        {
            int u = e.first;
            int v = e.second;
            if (u >= 0 && v >= 0 &&
                u < n && v < n)
            {
                const CPoint& pu = m_nodes[u];
                const CPoint& pv = m_nodes[v];

                // 엣지 선
                dc.MoveTo(pu);
                dc.LineTo(pv);

                // 엣지 길이(픽셀 기준) 텍스트
                double len = Distance(u, v);
                CString text;
                text.Format(L"%.0f", len);  // 소수점 없이 정수로 표시

                int midX = (pu.x + pv.x) / 2;
                int midY = (pu.y + pv.y) / 2;

                dc.TextOut(midX + 3, midY + 3, text); // 살짝 옆에 표시
            }
        }

        dc.SelectObject(pOldPen);
    }

    // 최단 경로 엣지(굵은 빨간 선) 그리기
    if (m_shortestPath.size() >= 2)
    {
        CPen penSP(PS_SOLID, 3, RGB(255, 0, 0)); // 굵은 빨간 선
        CPen* pOldPen = dc.SelectObject(&penSP);

        for (size_t i = 0; i + 1 < m_shortestPath.size(); ++i)
        {
            int a = m_shortestPath[i];
            int b = m_shortestPath[i + 1];
            if (a >= 0 && b >= 0 &&
                a < n && b < n)
            {
                dc.MoveTo(m_nodes[a]);
                dc.LineTo(m_nodes[b]);
            }
        }

        dc.SelectObject(pOldPen);
    }

    // 노드 그리기 (색: 기본/엣지 연결/최단 경로)
    const int R = 4;

    // 어떤 노드가 엣지에 포함되는지, 최단경로에 포함되는지 미리 표시
    std::vector<bool> inEdge(n, false);
    for (const auto& e : m_edges)
    {
        if (e.first >= 0 && e.first < n) inEdge[e.first] = true;
        if (e.second >= 0 && e.second < n) inEdge[e.second] = true;
    }

    std::vector<bool> inSP(n, false);
    for (int idx : m_shortestPath)
    {
        if (idx >= 0 && idx < n)
            inSP[idx] = true;
    }

    CBrush brushNormal(RGB(0, 0, 0));   // 기본: 검정
    CBrush brushEdge(RGB(0, 0, 255));   // 엣지 포함 노드: 파랑
    CBrush brushSP(RGB(255, 0, 0));     // 최단 경로 노드: 빨강

    for (int i = 0; i < n; ++i)
    {
        CBrush* pOldBrush = nullptr;

        if (inSP[i])
            pOldBrush = dc.SelectObject(&brushSP);     // 최단경로 노드
        else if (inEdge[i])
            pOldBrush = dc.SelectObject(&brushEdge);   // 엣지에 연결된 노드
        else
            pOldBrush = dc.SelectObject(&brushNormal); // 혼자 있는 노드

        CPoint pt = m_nodes[i];
        dc.Ellipse(pt.x - R, pt.y - R, pt.x + R, pt.y + R);

        dc.SelectObject(pOldBrush);
    }
}


// === 마우스 입력 처리 ===

void CChildView::OnLButtonDown(UINT nFlags, CPoint point)
{
    bool bCtrl = (nFlags & MK_CONTROL) != 0;
    bool bShift = (nFlags & MK_SHIFT) != 0;
    bool bAlt = (GetKeyState(VK_MENU) & 0x8000) != 0;

    const double PICK_RADIUS = 15.0; // 노드 선택 허용 거리(픽셀)

    // Ctrl + 클릭 → 새 노드 생성
    if (bCtrl && !bShift && !bAlt)
    {
        m_nodes.push_back(point);

        // 그래프 구조가 바뀌었으니, 이전 최단경로는 지움
        m_shortestPath.clear();
        m_edgeFirstNode = -1;
        m_pathFirstNode = -1;

        Invalidate();
    }
    // Alt + 클릭 → 두 노드 잇는 엣지 생성
    else if (!bCtrl && !bShift && bAlt)
    {
        int node = FindNearestNode(point, PICK_RADIUS);
        if (node == -1)
        {
            AfxMessageBox(L"Alt: 기존 노드 근처를 클릭해야 합니다.");
        }
        else
        {
            if (m_edgeFirstNode == -1)
            {
                // 첫 번째 노드 선택
                m_edgeFirstNode = node;
            }
            else
            {
                // 두 번째 노드 선택 → 엣지 생성
                int a = m_edgeFirstNode;
                int b = node;
                if (a != b)
                {
                    // 중복 엣지인지 확인
                    bool exists = false;
                    for (const auto& e : m_edges)
                    {
                        if ((e.first == a && e.second == b) ||
                            (e.first == b && e.second == a))
                        {
                            exists = true;
                            break;
                        }
                    }
                    if (!exists)
                        m_edges.push_back({ a, b });
                }

                m_edgeFirstNode = -1; // 다음 엣지를 위해 초기화
            }

            // 엣지가 추가되었으니 이전 최단 경로는 제거
            m_shortestPath.clear();
            m_pathFirstNode = -1;

            Invalidate();
        }
    }
    // Ctrl + Shift + 클릭 → 두 노드 사이 최단 경로
    else if (bCtrl && bShift && !bAlt)
    {
        int node = FindNearestNode(point, PICK_RADIUS);
        if (node == -1)
        {
            AfxMessageBox(L"Ctrl+Shift: 기존 노드 근처를 클릭해야 합니다.");
        }
        else
        {
            if (m_pathFirstNode == -1)
            {
                // 출발 노드 선택
                m_pathFirstNode = node;
            }
            else
            {
                // 도착 노드 선택 → 최단 경로 계산
                int start = m_pathFirstNode;
                int end = node;

                m_pathFirstNode = -1;

                ComputeShortestPath(start, end); // m_shortestPath 갱신
                Invalidate();
            }
        }
    }

    CWnd::OnLButtonDown(nFlags, point);
}
