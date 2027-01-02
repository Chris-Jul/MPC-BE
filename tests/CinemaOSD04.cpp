// g++ -std=c++17 -Isrc/apps/mplayerc tests/CinemaOSD04.cpp -o cinema-test
#include "CinemaOSDGeometry.h"
#include <cassert>
#include <map>
#include <iostream>

struct Profile {
    std::map<std::wstring,int> values;
    void WriteInt(const wchar_t* section,const wchar_t* key,int value) {
        values[std::wstring(section)+L"/"+key] = value;
    }
    void ReadInt(const wchar_t* section,const wchar_t* key,int& value,int,int) {
        auto it=values.find(std::wstring(section)+L"/"+key);
        if (it!=values.end()) value=it->second;
    }
};

int main() {
    using namespace CinemaOSDGeometry;
    CinemaSettings s;
    Profile p;
    assert(!s.Current().mouse && !s.Current().pause && !s.Current().window);
    assert(s.Current().times==100 && s.profiles[1].times==80);
    s.active=1;
    for (auto& f:CinemaFields) {
        s.profiles[0].*f.member=f.high;
        s.profiles[1].*f.member=f.low;
    }
    s.Transfer(p,true);
    CinemaSettings t;
    t.Transfer(p,false);
    assert(t.active==1);
    for (auto& f:CinemaFields) {
        assert(t.profiles[0].*f.member==f.high);
        assert(t.profiles[1].*f.member==f.low);
    }
    p.WriteInt(L"CinemaOSD",L"Profile",9);
    p.WriteInt(L"CinemaOSD.Monitor",L"Times",-2);
    t.Transfer(p,false);
    assert(t.active==1 && t.Current().times==50);
    CinemaStyle style;
    const std::wstring name=L"English, English (Audio 1) [Default] (Dolby Digital Plus + Atmos, 48.0 kHz, 5.1 chn, 576 kbit/s)";
    assert(TrackLabel(name,true,style)==L"English (Audio 1) (Dolby Digital Plus + Atmos, 48.0 kHz, 5.1 chn, 576 kbit/s)");
    style.details=0;
    assert(TrackLabel(name,true,style)==L"English (Audio 1)");
    assert(TrackLabel(L"French, French [Default, Forced]",false,style)==L"French");
    assert(TrackLabel(L"French, French Forced",false,style)==L"French Forced");
    assert(TrackLabel(L"French, French (Commentary)",true,style)==L"French (Commentary)");
    assert(TrackLabel(L"French, French [SDH]",false,style)==L"French [SDH]");
    style.simplify=0;
    assert(TrackLabel(L"French, French [Forced]",false,style)==L"French, French [Forced]");
    int runs=0;
    for (int w:{640,1280,1920,3840}) for (double ratio:{1.33,1.78,2.39,3.55}) {
        const int h=static_cast<int>(w/ratio);
        for (int times:{50,100,150}) for (int scale:{50,80,150})
        for (int margin:{20,40,100}) for (int cap:{0,1,7,24}) for (int i:{0,42,99}) {
            style.times=times;
            style.bar=150;
            style.audio=style.subs=scale;
            style.horizontal=style.vertical=margin;
            style.rows=cap;
            auto metrics=Measure(static_cast<float>(w),static_cast<float>(h),style);
            auto panel=LayoutTracks(w,h,100,i,9999,style,i%2==0);
            assert(panel.first<=i && panel.first+panel.count>i);
            assert(panel.first>=0 && panel.first+panel.count<=100);
            assert(!cap || panel.count<=cap);
            assert(panel.x>=0 && panel.x+panel.width<=w);
            assert(panel.y>=metrics.top-.01f && panel.y+panel.height<=metrics.bottom+.01f);
            assert(panel.row>0 && panel.width>0);
            ++runs;
        }
    }
    std::cout << runs << " layouts and profile/label checks passed\n";
}
