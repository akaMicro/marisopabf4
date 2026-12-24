#pragma once
#include "art.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace Mariposa {
inline constexpr const char* pages[] = {
    "Aimbot", "Weapons", "Visuals", "Radar", "Spectator list",
    "Infantry alert", "Misc", "Friends", "Blacklist", "Settings"
};
inline constexpr int icons[] = {1,2,3,4,5,6,7,5,8,10};
inline constexpr int count = sizeof(pages)/sizeof(*pages);

inline ImVec4 color(int r, int g, int b, int a = 255) {
    return {r/255.f, g/255.f, b/255.f, a/255.f};
}
inline float bound(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
inline ImVec2 offset(ImVec2 p, float x, float y) { return {p.x+x, p.y+y}; }
inline float ease(float a, float b) {
    return a+(b-a)*(1.f-std::exp(-15.f*ImGui::GetIO().DeltaTime));
}
inline void icon(ImDrawList* draw, int index, ImVec2 p, ImU32 ink) {
    auto path = art::icons[index];
    while (*path) {
        int n = *path++;
        for (int i=1; i<n; ++i)
            draw->AddLine(offset(p,path[2*i-2],path[2*i-1]),offset(p,path[2*i],path[2*i+1]),ink,1.6f);
        path += n*2;
    }
}
struct Menu {
    int selected = 0;
    bool expanded = true, frosted = false;
    ImVec4 accent = color(245,52,110);
    float slide = 1, hover[count] = {};
    ImFont *body = nullptr, *bold = nullptr;
    int mark = -1;
    ImGuiStyle saved;
    ImVec4 surface, card, muted, emphasis, wash;
    ImVec2 paneSize;
    bool split = false;
    int visiblePage = 0;

    static ImFont* face(ImFontAtlas* atlas, const char* name) {
        const char* root = std::getenv("WINDIR");
        if (!root) return nullptr;
        char file[512];
        int n = std::snprintf(file, sizeof(file), "%s\\Fonts\\%s.ttf",root,name);
        if (n<0 || n>=static_cast<int>(sizeof(file))) return nullptr;
        auto f = std::fopen(file, "rb");
        if (!f) return nullptr;
        std::fclose(f);
        ImFontConfig fc;
        fc.OversampleH=2;
        return atlas->AddFontFromFileTTF(file,15.f,&fc,atlas->GetGlyphRangesCyrillic());
    }
    void initialize() {
        auto* atlas = ImGui::GetIO().Fonts;
        if (!atlas->Fonts.Size) atlas->AddFontDefault();
        body=face(atlas,"tahoma");
        if (!body) body=atlas->Fonts[0];
        bold=face(atlas,"tahomabd");
        if (!bold) bold=body;
        mark=atlas->AddCustomRectRegular(56,56);
        if (!atlas->Build() || mark<0) { mark=-1; return; }
        unsigned char* pixels=nullptr;
        int w=0,h=0;
        atlas->GetTexDataAsAlpha8(&pixels,&w,&h);
        auto* rect=atlas->GetCustomRectByIndex(mark);
        if (!pixels || !rect->IsPacked() || rect->X+56>w || rect->Y+56>h) { mark=-1; return; }
        for (int y=0;y<56;++y)
            std::memcpy(pixels+(rect->Y+y)*w+rect->X,art::mark[y],56);
    }
    void palette() {
        auto& s=ImGui::GetStyle();
        s.WindowPadding={14,14}; s.FramePadding={7,5};
        s.ItemSpacing={7,8}; s.ItemInnerSpacing={7,5}; s.IndentSpacing=16;
        s.WindowRounding=11; s.ChildRounding=9; s.PopupRounding=8;
        s.FrameRounding=5; s.GrabRounding=6; s.ScrollbarRounding=6;
        s.WindowBorderSize=0; s.PopupBorderSize=1; s.ChildBorderSize=0; s.FrameBorderSize=0;
        s.ScrollbarSize=9; s.GrabMinSize=10;
        auto* c=s.Colors;
        surface=frosted ? color(191,211,232,194) : color(15,16,18,251);
        card=frosted ? color(241,247,255,132) : color(21,22,24);
        muted=frosted ? color(52,67,87) : color(159,162,174);
        emphasis=frosted ? color(14,24,37) : color(255,255,255);
        wash={accent.x,accent.y,accent.z,frosted?.22f:.15f};
        c[ImGuiCol_Text]=frosted ? color(23,34,50) : color(227,229,235);
        c[ImGuiCol_TextDisabled]=muted;
        c[ImGuiCol_WindowBg]=surface;
        c[ImGuiCol_ChildBg]=card;
        c[ImGuiCol_PopupBg]=frosted ? color(224,235,248,252) : color(25,26,30,253);
        c[ImGuiCol_Border]=c[ImGuiCol_Separator]=frosted ? color(255,255,255,154):color(47,49,54);
        c[ImGuiCol_Button]=c[ImGuiCol_FrameBg]=frosted ? color(255,255,255,150):color(11,12,14);
        c[ImGuiCol_Header]=frosted ? color(255,255,255,135):color(30,31,36);
        c[ImGuiCol_HeaderHovered]=c[ImGuiCol_FrameBgHovered]=c[ImGuiCol_ButtonHovered]=
            frosted ? color(255,255,255,210):color(39,41,47);
        c[ImGuiCol_ButtonActive]=c[ImGuiCol_HeaderActive]=c[ImGuiCol_FrameBgActive]=c[ImGuiCol_TextSelectedBg]=wash;
        c[ImGuiCol_SliderGrab]=c[ImGuiCol_SliderGrabActive]=c[ImGuiCol_CheckMark]=accent;
        c[ImGuiCol_ScrollbarBg]=c[ImGuiCol_ResizeGrip]=color(0,0,0,0);
        c[ImGuiCol_ScrollbarGrab]=muted;
        c[ImGuiCol_ScrollbarGrabHovered]=c[ImGuiCol_ScrollbarGrabActive]=accent;
        c[ImGuiCol_ResizeGripHovered]=c[ImGuiCol_ResizeGripActive]=accent;
        c[ImGuiCol_SeparatorHovered]=c[ImGuiCol_SeparatorActive]=accent;
    }
    void sidebar(ImVec2 origin,float width,float height,bool& open) {
        auto* d=ImGui::GetWindowDrawList();
        auto text=ImGui::GetColorU32(emphasis);
        auto dim=ImGui::GetColorU32(muted);
        auto back=ImGui::GetColorU32(surface);
        d->AddRectFilled(origin,offset(origin,width,52),back,10);
        d->AddRectFilled(offset(origin,0,62),offset(origin,width,height),back,10);
        ImGui::SetCursorScreenPos(origin);
        if (ImGui::InvisibleButton("##menu",{width,52},ImGuiButtonFlags_EnableNav)) expanded=!expanded;
        for (int i=0;i<3;i++) d->AddLine(offset(origin,22,20+i*6.f),offset(origin,40,20+i*6.f),
            ImGui::IsItemHovered()?ImGui::GetColorU32(accent):text,1.8f);
        if (width>63) {
            d->PushClipRect(origin,offset(origin,width-6,52),true);
            d->AddText(bold,15,offset(origin,55,18),ImGui::GetColorU32(ImGuiCol_Text,slide),"Menu");
            d->PopClipRect();
        }
        ImGui::SetCursorScreenPos(offset(origin,7,72));
        ImGui::PushStyleColor(ImGuiCol_ChildBg,color(0,0,0,0));
        ImGui::BeginChild("##nav",{width-14,height-131},0,ImGuiWindowFlags_NoBackground);
        auto* nav=ImGui::GetWindowDrawList();
        for (int i=0;i<count;i++) {
            if (i==0 || i==2 || i==6 || i==9) {
                ImVec2 p=ImGui::GetCursorScreenPos();
                const char* label=i==0?"main":i==2?"display":i==6?"tools":"system";
                if (slide>.62f) nav->AddText(body,13,offset(p,11,0),ImGui::GetColorU32(ImGuiCol_TextDisabled,(slide-.62f)/.38f),label);
                nav->AddLine(offset(p,10+slide*50,7),offset(p,ImGui::GetContentRegionAvail().x-8,7),ImGui::GetColorU32(ImGuiCol_Separator));
                ImGui::Dummy({1,14});
            }
            ImVec2 p=ImGui::GetCursorScreenPos();
            float w=ImGui::GetContentRegionAvail().x;
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("##link",{w,34},ImGuiButtonFlags_EnableNav)) selected=i;
            bool hot=ImGui::IsItemHovered();
            hover[i]=ease(hover[i],hot?1.f:0.f);
            bool on=i==selected;
            if (on || hover[i]>.01f) nav->AddRectFilled(p,offset(p,w,34),
                on?ImGui::GetColorU32(wash):ImGui::GetColorU32(ImGuiCol_FrameBgHovered,hover[i]),7);
            icon(nav,icons[i],offset(p,15,9),on?ImGui::GetColorU32(accent):hot?text:dim);
            if (w>48) {
                nav->PushClipRect(p,offset(p,w-2,34),true);
                nav->AddText(on?bold:body,15,offset(p,44,9),ImGui::GetColorU32(on?ImGuiCol_Text:ImGuiCol_TextDisabled,slide),pages[i]);
                nav->PopClipRect();
            }
            if (hot && slide<.95f) ImGui::SetTooltip("%s",pages[i]);
            ImGui::PopID();
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();
        ImVec2 close=offset(origin,7,height-46);
        d->AddLine(offset(close,10,-6),offset(close,width-24,-6),ImGui::GetColorU32(ImGuiCol_Separator));
        ImGui::SetCursorScreenPos(close);
        if (ImGui::InvisibleButton("##close",{width-14,38},ImGuiButtonFlags_EnableNav)) open=false;
        ImU32 ink=ImGui::IsItemHovered()?ImGui::GetColorU32(accent):dim;
        d->AddLine(offset(close,18,13),offset(close,29,24),ink,1.8f);
        d->AddLine(offset(close,29,13),offset(close,18,24),ink,1.8f);
        if (width>103) d->AddText(body,15,offset(close,44,11),ImGui::GetColorU32(ImGuiCol_TextDisabled,slide),"Close");
    }

    bool begin(bool& open) {
        saved=ImGui::GetStyle();
        palette();
        ImGui::PushFont(body);
        ImVec2 screen=ImGui::GetIO().DisplaySize;
        float ww=bound(screen.x-24,360,1200), wh=bound(screen.y-24,280,920);
        ImGui::SetNextWindowSizeConstraints({bound(ww,0,570),bound(wh,0,380)},{ww,wh});
        ImGui::SetNextWindowSize({bound(ww,0,1080),bound(wh,0,810)},ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowPos({screen.x*.5f,screen.y*.5f},ImGuiCond_FirstUseEver,{.5f,.5f});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
        bool show=ImGui::Begin("mariposa###mariposa_menu",nullptr,ImGuiWindowFlags_NoTitleBar|
            ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar();
        if (!show) return false;
        ImVec2 org=ImGui::GetWindowPos(),size=ImGui::GetWindowSize();
        if (!ImGui::GetIO().WantTextInput && !ImGui::IsAnyItemActive() &&
            ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
            !ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId|ImGuiPopupFlags_AnyPopupLevel)) {
            if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) selected=(selected+count-1)%count;
            if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) selected=(selected+1)%count;
        }
        slide=ease(slide,expanded?1.f:0.f);
        float rail=std::round(62+slide*116);
        sidebar(org,rail,size.y,open);
        visiblePage=selected;
        auto* d=ImGui::GetWindowDrawList();
        ImVec2 p=offset(org,rail+10,0);
        float w=size.x-rail-10;
        d->AddRectFilled(p,offset(p,w,size.y),ImGui::GetColorU32(surface),11);
        auto ink=ImGui::GetColorU32(emphasis);
        auto tint=ImGui::GetColorU32(accent);
        if (mark>=0) {
            auto* a=ImGui::GetIO().Fonts;
            ImVec2 uv0,uv1;
            a->CalcCustomRectUV(a->GetCustomRectByIndex(mark),&uv0,&uv1);
            d->AddImage(a->TexID,offset(p,15,13),offset(p,43,41),uv0,uv1,tint);
        }
        d->AddText(bold,15,offset(p,49,19),ink,"mariposa");
        const char* name=pages[visiblePage];
        float labelW=ImGui::CalcTextSize(name).x;
        if(w>labelW+142) d->AddText(body,15,offset(p,w-20-labelW,19),ImGui::GetColorU32(muted),name);
        ImVec2 bar=offset(p,14,size.y-48);
        d->AddLine(bar,offset(bar,w-28,0),ImGui::GetColorU32(ImGuiCol_Separator));
        ImGui::SetCursorScreenPos(offset(bar,2,11));
        ImGui::SetNextItemWidth(110);
        int theme=frosted?1:0;
        if (ImGui::Combo("##palette",&theme,"Black\0Frosted\0")) frosted=theme==1;
        ImGui::SameLine();
        ImGui::ColorEdit3("##accent",&accent.x,ImGuiColorEditFlags_NoInputs|ImGuiColorEditFlags_NoLabel|ImGuiColorEditFlags_NoOptions);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("Menu accent");
        if (w>380) d->AddText(body,13,offset(bar,w-167,17),ImGui::GetColorU32(muted),"Left / Right    Switch tab");
        d->AddLine(offset(bar,w-29,37),offset(bar,w-21,29),ImGui::GetColorU32(muted),1.5f);
        d->AddLine(offset(bar,w-23,37),offset(bar,w-21,35),ImGui::GetColorU32(muted),1.5f);
        split=w>=806 && visiblePage!=count-1;
        paneSize={split?std::floor((w-34)*.5f):w-22,size.y-113};
        ImGui::SetCursorScreenPos(offset(p,11,54));
        ImGui::PushID(visiblePage);
        panel("##primary");
        return true;
    }
    void panel(const char* id) {
        ImGui::BeginChild(id,paneSize,ImGuiChildFlags_AlwaysUseWindowPadding,ImGuiWindowFlags_HorizontalScrollbar);
        ImGui::PushTextWrapPos(ImGui::GetCursorPosX()+paneSize.x-40);
    }
    void next_panel() {
        if (!split) { ImGui::Separator(); return; }
        ImGui::PopTextWrapPos();
        ImGui::EndChild();
        ImGui::SameLine(0,12);
        panel("##secondary");
    }
    void end(bool show) {
        if (show) {
            ImGui::PopTextWrapPos();
            ImGui::EndChild();
            ImGui::PopID();
        }
        ImGui::End();
        ImGui::PopFont();
        ImGui::GetStyle()=saved;
    }

    bool toggle(const char* label,bool* value) {
        ImVec2 p=ImGui::GetCursorScreenPos();
        float width=bound(paneSize.x-26-ImGui::GetCursorPosX(),95,1000);
        float height=ImGui::GetFrameHeight();
        float tw=ImGui::CalcTextSize(label,nullptr,true).x;
        if (tw+48>width) width=tw+48;
        ImGuiID id=ImGui::GetID(label);
        bool pressed=ImGui::InvisibleButton(label,{width,height},ImGuiButtonFlags_EnableNav);
        if (pressed) *value=!*value;
        if (!ImGui::IsItemVisible()) return pressed;
        auto* store=ImGui::GetStateStorage();
        float t=ease(store->GetFloat(id,*value?1.f:0.f),*value?1.f:0.f);
        store->SetFloat(id,t);
        ImDrawList* d=ImGui::GetWindowDrawList();
        const char* stop=std::strstr(label,"##");
        d->AddText(body,15,offset(p,0,(height-15)/2),ImGui::GetColorU32(ImGuiCol_Text),label,stop);
        auto track=frosted?color(61,77,94,145):color(52,54,59);
        ImVec4 bg={track.x+(accent.x-track.x)*t,track.y+(accent.y-track.y)*t,
            track.z+(accent.z-track.z)*t,track.w+(1-track.w)*t};
        if (ImGui::IsItemHovered()) { bg.x+=.055f; bg.y+=.055f; bg.z+=.055f; }
        ImVec2 a=offset(p,width-32,(height-18)*.5f);
        d->AddRectFilled(a,offset(a,32,18),ImGui::GetColorU32(bg),9);
        bool bright=.299f*bg.x+.587f*bg.y+.114f*bg.z>.65f;
        d->AddCircleFilled(offset(a,9.f+14*t,9),7,ImGui::GetColorU32(bright?color(18,22,32):color(255,255,255)),24);
        return pressed;
    }
};
inline Menu menu;
}
