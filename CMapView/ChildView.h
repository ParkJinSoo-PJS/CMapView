// ChildView.h: CChildView 클래스의 인터페이스
//

#pragma once

#include <vector>
#include <queue>
#include <limits>
#include <cmath>
#include <algorithm>
#include <utility>     // std::pair

// CChildView 창

class CChildView : public CWnd
{
    // 생성입니다.
public:
    CChildView();

    // 특성입니다.
public:
    // 지도 이미지
    CImage  m_imgMap;
    bool    m_bImageLoaded;

    // 그래프 데이터
    std::vector<CPoint>              m_nodes;        // 노드(점) 목록
    std::vector<std::pair<int, int>>  m_edges;        // 엣지 목록 (노드 인덱스 쌍)
    std::vector<int>                 m_shortestPath; // 최단 경로 노드 인덱스들

    // 입력 상태
    int m_edgeFirstNode;    // Alt: 엣지 만들 때 첫 번째 노드
    int m_pathFirstNode;    // Ctrl+Shift: 최단 경로 출발 노드

    // 유틸 함수
    double Distance(int i, int j) const;                     // 두 노드 사이 거리
    int    FindNearestNode(CPoint pt, double maxDist);       // 클릭 위치 근처 노드 찾기
    void   ComputeShortestPath(int startIndex, int endIndex);// 최단경로 계산

    // 재정의입니다.
protected:
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);

    // 구현입니다.
public:
    virtual ~CChildView();

protected:
    // 생성된 메시지 맵 함수
    afx_msg int  OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnPaint();
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    DECLARE_MESSAGE_MAP()
};
