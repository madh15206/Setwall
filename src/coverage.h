#pragma once
// Half-open desktop rectangles in physical pixels. No heap allocations,
// screenshots, window titles or dependencies on Win32 in this calculation.
struct Box {
    int left,top,right,bottom;
    bool valid() const {return left<right && top<bottom;}
    bool contains(Box r) const {
        return left<=r.left && top<=r.top && right>=r.right && bottom>=r.bottom;
    }
};
enum class Cover { Exposed, Single, Combined };

class DesktopCoverage {
    static constexpr int limit=64;
    Box work,open[limit];
    int count;
    bool uncertain=false;
    Cover result=Cover::Exposed;
    bool append(Box b) {
        if(!b.valid())return true;
        if(count>=limit){uncertain=true;return false;}
        open[count++]=b;
        return true;
    }
public:
    explicit DesktopCoverage(Box screen):work(screen),count(1) {open[0]=screen;}
    Cover state() const {return result;}
    Cover add(Box b) {
        if(result!=Cover::Exposed || !b.valid() || !work.valid())return result;
        if(b.contains(work))return result=Cover::Single;
        // On pathological fragmentation keep playing unless one window
        // independently covers the work area.
        if(uncertain)return result;
        for(int i=count-1;i>=0;i--) {
            Box a=open[i];
            Box cut={a.left>b.left?a.left:b.left, a.top>b.top?a.top:b.top,
                     a.right<b.right?a.right:b.right, a.bottom<b.bottom?a.bottom:b.bottom};
            if(!cut.valid())continue;
            open[i]=open[--count];
            if(!append({a.left,a.top,a.right,cut.top}) ||
               !append({a.left,cut.bottom,a.right,a.bottom}) ||
               !append({a.left,cut.top,cut.left,cut.bottom}) ||
               !append({cut.right,cut.top,a.right,cut.bottom}))return result;
        }
        if(!count)result=Cover::Combined;
        return result;
    }
};
struct WindowFacts {
    bool visible,minimized,cloaked,shell,utility,opaque;
};
inline bool countsAsCover(WindowFacts f) {
    return f.visible && !f.minimized && !f.cloaked && !f.shell && !f.utility && f.opaque;
}
