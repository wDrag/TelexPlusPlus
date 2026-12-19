// Check the HICON returned to the tray, including Windows' actual alpha blend.
#include "Desktop.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {
#define EXPECT(ok) do { if (!(ok)) { \
    fprintf(stderr, "FAIL icon line %d: %s\n", __LINE__, #ok); exit(2); \
} } while (0)

constexpr DWORD blue=0x1e63d5, orangeRed=0xd63c06, grey=0x35404e;

vector<DWORD> inspect(HICON icon, int side, DWORD color, wchar_t letter) {
    ICONINFO desc{};
    EXPECT(icon && GetIconInfo(icon, &desc) && desc.fIcon);
    BITMAP bitmap{};
    EXPECT(GetObjectW(desc.hbmColor, sizeof(bitmap), &bitmap));
    EXPECT(bitmap.bmWidth == side && bitmap.bmHeight == side && bitmap.bmBitsPixel == 32);
    HDC dc=CreateCompatibleDC(nullptr);
    EXPECT(dc);
    BITMAPINFO info{};
    info.bmiHeader={sizeof(BITMAPINFOHEADER), side, -side, 1, 32, BI_RGB};
    vector<DWORD> pixels(side*side);
    EXPECT(GetDIBits(dc,desc.hbmColor,0,side,pixels.data(),&info,DIB_RGB_COLORS)==side);
    const int stride=((side+15)/16)*2;
    vector<BYTE> mask(stride*side);
    EXPECT(GetBitmapBits(desc.hbmMask,int(mask.size()),mask.data())==int(mask.size()));
    EXPECT(DeleteObject(desc.hbmMask) && DeleteObject(desc.hbmColor));

    // Measure visible letter bounds independently of transparent corners.
    int left=side, right=-1, top=side, bottom=-1, partial=0;
    double area=0, dx=0, dy=0;
    for (int y=0;y<side;++y) for (int x=0;x<side;++x) {
        const DWORD p=pixels[y*side+x];
        const int alpha=p>>24;
        EXPECT((pixels[y*side+(side-1-x)]>>24)==DWORD(alpha));
        EXPECT((pixels[(side-1-y)*side+x]>>24)==DWORD(alpha));
        EXPECT(bool(mask[y*stride+x/8] & (0x80>>(x%8))) == (alpha==0));
        if (alpha<255) {
            partial+=alpha>0;
            for (int shift:{0,8,16}) {
                int value=(p>>shift)&255;
                int base=(color>>shift)&255;
                EXPECT(value==(alpha ? base : 0));
            }
            continue;
        }
        if (letter==L'V') EXPECT(p==pixels[y*side+(side-1-x)]);
        if (letter==L'E') EXPECT(p==pixels[(side-1-y)*side+x]);
        // Measure the channel with the strongest contrast against white.
        const int channel=letter==L'E' ? 16 : 0;
        const int value=(p>>channel)&255, bg=(color>>channel)&255;
        const double ink=double(value-bg)/(255-bg);
        EXPECT(ink>=0 && ink<=1);
        area+=ink;
        dx+=ink*(x+.5-side*.5);
        dy+=ink*(y+.5-side*.5);
        if (ink>=.5) {
            left=std::min(left,x); right=std::max(right,x);
            top=std::min(top,y); bottom=std::max(bottom,y);
        }
    }
    EXPECT(!pixels.front() && !pixels.back() && partial>=8);
    EXPECT(pixels[side/2]==(0xff000000|color));
    EXPECT(left==side-right-1 && top==side-bottom-1);
    EXPECT(bottom-top+1==2*std::round(side*.31));
    EXPECT(area>.14*side*side && area<.19*side*side);
    EXPECT(std::abs(dx/area)<1 && std::abs(dy/area)<1);

    // Check composited pixels on light and dark surfaces. A double-premultiplied
    // corner, an opaque colour key or a black matte fails this comparison.
    void* data=nullptr;
    auto target=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&data,nullptr,0);
    EXPECT(target && data);
    auto previous=SelectObject(dc,target);
    auto output=static_cast<DWORD*>(data);
    for (DWORD background:{0xfff5f7fau,0xff1b2029u}) {
        std::fill_n(output,side*side,background);
        EXPECT(DrawIconEx(dc,0,0,icon,side,side,0,nullptr,DI_NORMAL));
        GdiFlush();
        for (size_t n=0;n<pixels.size();++n) for (int shift:{0,8,16}) {
            int value=(output[n]>>shift)&255;
            int base=(background>>shift)&255;
            int alpha=pixels[n]>>24;
            int fg=(pixels[n]>>shift)&255;
            int expected=(fg*alpha + base*(255-alpha)+127)/255;
            EXPECT(std::abs(value-expected)<=1);
        }
    }
    SelectObject(dc,previous);
    EXPECT(DeleteObject(target) && DeleteDC(dc) && DestroyIcon(icon));
    return pixels;
}
}

void iconTests() {
    const int saved=vUseGrayIcon;
    for (int size:{16,20,24,32}) for (int greyMode:{0,1}) {
        vUseGrayIcon=greyMode;
        auto e=inspect(desktop::icon(L'E',size),size,greyMode?grey:blue,L'E');
        auto v=inspect(desktop::icon(L'V',size),size,greyMode?grey:orangeRed,L'V');
        EXPECT(e!=v);
    }
    // Same sequence as the host: replace the handle before releasing it.
    auto process=GetCurrentProcess();
    const auto gdi=GetGuiResources(process,GR_GDIOBJECTS);
    const auto user=GetGuiResources(process,GR_USEROBJECTS);
    HICON previous=nullptr;
    for (int i=0;i<512;++i) {
        vUseGrayIcon=(i>>1)&1;
        HICON next=desktop::icon(i%2?L'E':L'V');
        EXPECT(next && next!=previous);
        if (previous) EXPECT(DestroyIcon(previous));
        previous=next;
    }
    EXPECT(DestroyIcon(previous));
    GdiFlush();
    EXPECT(GetGuiResources(process,GR_GDIOBJECTS)==gdi);
    EXPECT(GetGuiResources(process,GR_USEROBJECTS)==user);
    vUseGrayIcon=saved;
    printf("PASS 16 tray icons, 32 Windows composites, 512 switches, no net GDI/USER handles\n");
}
