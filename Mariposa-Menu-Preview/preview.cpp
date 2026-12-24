#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include "imgui.h"
#include "backends/imgui_impl_dx11.h"
#include "backends/imgui_impl_win32.h"
#include "Mariposa/menu.hpp"
#include <cwchar>
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace {
ID3D11Device* device{};
ID3D11DeviceContext* context{};
IDXGISwapChain* chain{};
ID3D11RenderTargetView* target{};
UINT width=0,height=0;
bool create_target() {
    ID3D11Texture2D* buffer{};
    if(FAILED(chain->GetBuffer(0,IID_PPV_ARGS(&buffer)))) return false;
    auto hr=device->CreateRenderTargetView(buffer,nullptr,&target);
    buffer->Release();
    return SUCCEEDED(hr);
}
LRESULT CALLBACK window_proc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd,msg,wp,lp)) return 1;
    switch(msg) {
        case WM_SIZE: if(wp!=SIZE_MINIMIZED) {width=LOWORD(lp);height=HIWORD(lp);} return 0;
        case WM_GETMINMAXINFO: reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize={640,490}; return 0;
        case WM_DESTROY: PostQuitMessage(0);return 0;
        case WM_SYSCOMMAND: if((wp&0xfff0)==SC_KEYMENU) return 0;break;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
void background() {
    auto* d=ImGui::GetBackgroundDrawList();
    ImVec2 s=ImGui::GetIO().DisplaySize;
    bool light=Mariposa::menu.frosted;
    auto rgb=[](int r,int g,int b){return IM_COL32(r,g,b,255);};
    d->AddRectFilledMultiColor({0,0},s,light?rgb(84,136,172):rgb(24,26,36),light?rgb(49,80,115):rgb(9,11,16),
        light?rgb(120,168,185):rgb(27,12,21),light?rgb(185,204,215):rgb(10,10,13));
    for(int k=0;k<5;++k) {
        float last=0;
        for(int j=0;j<=120;++j) {
            float x=j/120.f;
            float y=s.y*(.45f+.095f*k+.092f*std::sin(6*x+k*1.8f)+.022f*std::sin(21*x+.7f*k)+.006f*std::sin(77*x+k));
            if(j) d->AddQuadFilled({(j-1)*s.x/120.f,last},{x*s.x,y},{x*s.x,s.y},{(j-1)*s.x/120.f,s.y},
                    light?IM_COL32(20,43,70,53):IM_COL32(6,9,14,44));
            last=y;
        }
    }
}
void sample() {
    using namespace Mariposa;
    struct Display { bool labels=true, grid=false, border=true; int size=22; float opacity=.88f; };
    static Display entries[count];
    auto& item=entries[menu.visiblePage];
    auto heading=[](const char* title) {
        ImGui::PushFont(menu.bold);
        ImGui::TextColored(menu.emphasis,"%s",title);
        ImGui::PopFont();
        ImGui::Separator();
    };
    heading(pages[menu.visiblePage]);
    menu.toggle("Show label",&item.labels);
    menu.toggle("Grid",&item.grid);
    menu.toggle("Frame",&item.border);
    ImGui::Spacing();
    heading("Icon");
    ImGui::SetNextItemWidth(150);
    ImGui::SliderInt("Size",&item.size,14,44,"%d px");
    ImGui::SetNextItemWidth(150);
    ImGui::SliderFloat("Opacity",&item.opacity,.1f,1.f,"%.2f");
    if (ImGui::Button("Reset preview",{-1,29})) item=Display{};
    if(menu.visiblePage!=count-1) menu.next_panel();
    heading("Preview");
    auto* d=ImGui::GetWindowDrawList();
    ImVec2 a=ImGui::GetCursorScreenPos();
    float w=ImGui::GetContentRegionAvail().x-2;
    ImVec2 b=offset(a,w,196);
    d->AddRectFilled(a,b,ImGui::GetColorU32(ImGuiCol_FrameBg),8);
    if(item.border)d->AddRect(a,b,ImGui::GetColorU32(ImGuiCol_Border),8);
    if(item.grid) for(int i=12;i<w-8;i+=16)for(int y=12;y<192;y+=16)
        d->AddCircleFilled(offset(a,float(i),float(y)),1,ImGui::GetColorU32(ImGuiCol_TextDisabled,.28f));
    ImVec2 mid=offset(a,w/2,item.labels?77.f:98.f);
    auto path=art::icons[icons[menu.visiblePage]];
    ImVec4 c=menu.accent;c.w=item.opacity;
    float scale=item.size/16.f;
    while(*path){
        int n=*path++;
        auto pt=[&](int j){return offset(mid,(path[j*2]-8)*scale,(path[j*2+1]-8)*scale);};
        for(int i=1;i<n;i++)d->AddLine(pt(i-1),pt(i),ImGui::GetColorU32(c),1.6f*scale);
        path+=n*2;
    }
    if(item.labels) {
        auto* label=pages[menu.visiblePage];
        float length=ImGui::CalcTextSize(label).x;
        d->AddText(offset(a,(w-length)/2,120),ImGui::GetColorU32(ImGuiCol_Text),label);
    }
    ImGui::Dummy({w,196});
    ImGui::TextDisabled("Layout preview only");
}
}

int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR,int) {
    ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSW wc{};
    wc.lpfnWndProc=window_proc;wc.hInstance=instance;wc.lpszClassName=L"MariposaLayoutPreview";
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
    if(!RegisterClassW(&wc))return 1;
    RECT desktop{};
    SystemParametersInfoW(SPI_GETWORKAREA,0,&desktop,0);
    int w=static_cast<int>(Mariposa::bound(float(desktop.right-desktop.left-40),640,1260));
    int h=static_cast<int>(Mariposa::bound(float(desktop.bottom-desktop.top-40),490,940));
    HWND window=CreateWindowW(wc.lpszClassName,L"Mariposa  /  Menu preview",WS_OVERLAPPEDWINDOW,
        (desktop.left+desktop.right-w)/2,(desktop.top+desktop.bottom-h)/2,w,h,nullptr,nullptr,instance,nullptr);
    if(!window)return 2;
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount=2;sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.OutputWindow=window;
    sd.SampleDesc.Count=1;sd.Windowed=TRUE;sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
    auto setup=[&](D3D_DRIVER_TYPE type){
        return D3D11CreateDeviceAndSwapChain(nullptr,type,nullptr,0,nullptr,0,D3D11_SDK_VERSION,
            &sd,&chain,&device,nullptr,&context);
    };
    if(FAILED(setup(D3D_DRIVER_TYPE_HARDWARE)) && FAILED(setup(D3D_DRIVER_TYPE_WARP)))return 3;
    if(!create_target()) return 4;
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;
    io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    Mariposa::menu.initialize();
    if(!ImGui_ImplWin32_Init(window)||!ImGui_ImplDX11_Init(device,context))return 5;
    ShowWindow(window,SW_SHOWDEFAULT);
    bool open=true;
    int result=0;
    while(open) {
        MSG m;
        while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)) {
            if(m.message==WM_QUIT)open=false;
            TranslateMessage(&m);DispatchMessageW(&m);
        }
        if(!open)break;
        if(IsIconic(window)){Sleep(32);continue;}
        if(width && height) {
            context->OMSetRenderTargets(0,nullptr,nullptr);
            target->Release();target=nullptr;
            if(FAILED(chain->ResizeBuffers(0,width,height,DXGI_FORMAT_UNKNOWN,0))||!create_target()){result=6;break;}
            width=height=0;
        }
        ImGui_ImplDX11_NewFrame();ImGui_ImplWin32_NewFrame();ImGui::NewFrame();
        background();
        bool show=Mariposa::menu.begin(open);
        if(show) sample();
        Mariposa::menu.end(show);
        ImGui::Render();
        float clear[4]={0,0,0,1};
        context->OMSetRenderTargets(1,&target,nullptr);
        context->ClearRenderTargetView(target,clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        auto hr=chain->Present(1,0);
        if(hr==DXGI_STATUS_OCCLUDED) Sleep(40);
        if(FAILED(hr)){result=7;break;}
    }
    ImGui_ImplDX11_Shutdown();ImGui_ImplWin32_Shutdown();ImGui::DestroyContext();
    if(target)target->Release();
    chain->Release();context->Release();device->Release();
    DestroyWindow(window);UnregisterClassW(wc.lpszClassName,instance);
    return result;
}
