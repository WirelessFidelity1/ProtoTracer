#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <fstream>
#include <sstream>
#include "Arduino.h"
#include "SmartMatrix.h"
#include "Adafruit_SSD1306.h"
#include "Adafruit_NeoPixel.h"
#include "Adafruit_APDS9960.h"
#include "USBHost_t36.h"
#include "EEPROM.h"
#include "Examples/Protogen/ProtogenHUB75Project.h"
#include "ExternalDevices/InputDevices/Menu/SaabStartup.h"

namespace Simulator { extern float audioLevel; extern bool deterministic; extern uint32_t simulatedMicros; }
static ProtogenHUB75Project project;
static bool running=true, audioEnabled=false;
static int previousMouseY=-1;
static double frameMs=0;
static constexpr int Width=1050, Height=690;

static uint8_t HID(WPARAM key) {
    switch(key) {
        case VK_UP:return 0x52; case VK_DOWN:return 0x51;
        case VK_LEFT:return 0x50; case VK_RIGHT:return 0x4f;
        case VK_RETURN:return 0x28; case VK_SPACE:return 0x2c;
        case VK_ESCAPE:return 0x29; case 'B':return 0x05; case 'M':return 0x10;
        case 'D':return 0x07;
        case 'R':return 0x15;
        case 'S':return 0x16;
        default:return 0;
    }
}
static void Key(WPARAM key,bool down) {
    uint8_t code=HID(key);
    if(code && down && Simulator::rawPress) Simulator::rawPress(code);
    if(code && !down && Simulator::rawRelease) Simulator::rawRelease(code);
}
static void Tick() {
    IntervalTimer::Service();
    ButtonHandler::UpdateUSB();
    Games::Instance().Update();
    project.Animate(float(millis()%5000)/5000);
    project.Render();
    project.Display();
}
static void Label(HDC dc,int x,int y,const char* text,COLORREF color=RGB(185,202,225)) {
    SetTextColor(dc,color); SetBkMode(dc,TRANSPARENT);
    TextOutA(dc,x,y,text,int(strlen(text)));
}
static void Blit(HDC dc,int x,int y,int w,int h,int scale,const uint32_t* pixels) {
    BITMAPINFO info={}; info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=w; info.bmiHeader.biHeight=-h;
    info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32; info.bmiHeader.biCompression=BI_RGB;
    SetStretchBltMode(dc,COLORONCOLOR);
    StretchDIBits(dc,x,y,w*scale,h*scale,0,0,w,h,pixels,&info,DIB_RGB_COLORS,SRCCOPY);
}
static void Draw(HDC dc) {
    RECT area={0,0,Width,Height}; HBRUSH bg=CreateSolidBrush(RGB(12,17,27)); FillRect(dc,&area,bg); DeleteObject(bg);
    auto font=CreateFontA(18,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,ANSI_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,"Segoe UI");
    auto old=SelectObject(dc,font);
    Label(dc,28,18,"PROTOTRACER / WINDOWS SIMULATOR",RGB(80,225,235));
    Label(dc,28,48,"Teensy HUB75 / shared renderer, menus, games and DVD. No board required.");
    uint32_t panel[2048];
    for(int p=0;p<2;++p) {
        Label(dc,28+p*490,85,p==0 ? "LEFT PANEL / 64 x 32" : "RIGHT PANEL / 64 x 32");
        for(int i=0;i<2048;++i) { auto c=Simulator::panels[p*2048+i]; panel[i]=(c.red<<16)|(c.green<<8)|c.blue; }
        Blit(dc,28+p*490,112,64,32,7,panel);
    }
    Label(dc,28,350,"OLED / 128 x 64");
    uint32_t oled[8192];
    for(int i=0;i<8192;++i) oled[i]=Simulator::oled[i] ? 0xbeeaff : 0x020609;
    Blit(dc,28,378,128,64,3,oled);
    Label(dc,450,350,"ACCENT LIGHTS / 176 LEDs");
    uint32_t accent[176];
    for(int i=0;i<176;++i) { auto c=Simulator::accents[i]; accent[i]=(c.red<<16)|(c.green<<8)|c.blue; }
    Blit(dc,450,380,176,1,3,accent);
    Label(dc,450,410,"ANTENNA / 5 LEDs");
    for(int i=0;i<5;++i) {
        uint32_t c=Simulator::antenna[i]; int b=Simulator::antennaBrightness;
        RECT r={450+i*34,438,474+i*34,462};
        HBRUSH brush=CreateSolidBrush(RGB(((c>>16)&255)*b/255,((c>>8)&255)*b/255,(c&255)*b/255));
        FillRect(dc,&r,brush); DeleteObject(brush);
    }
    Label(dc,450,480,Simulator::boop ? "BOOP: pressed" : "F2 / right mouse: hold to boop",Simulator::boop ? RGB(255,190,80) : RGB(185,202,225));
    char status[100]; snprintf(status,sizeof(status),"F3: synthetic audio %s   Wheel: level %.0f%%",audioEnabled ? "ON" : "OFF",Simulator::audioLevel*100);
    Label(dc,450,510,status);
    snprintf(status,sizeof(status),"Frame %.1f ms   /   BOOP setting: %s",frameMs,Menu::UseBoopSensor() ? "ON" : "OFF"); Label(dc,450,540,status);
    Label(dc,28,593,"Up: activities / back    Left / Right: select    Enter: settings / launch    Space: action");
    Label(dc,28,620,"B: blue screen   R: Matrix   D / 3 right-clicks: fans   M: mirror OLED   S: Saab startup");
    Label(dc,28,647,"Enable BOOP in settings for sensor actions. F2 works while typing. Close window to quit.");
    SelectObject(dc,old); DeleteObject(font);
}
static void Screenshot(const char* path) {
    HDC screen=GetDC(nullptr), dc=CreateCompatibleDC(screen);
    BITMAPINFO info={}; info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER); info.bmiHeader.biWidth=Width;
    info.bmiHeader.biHeight=-Height; info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32;
    void* data=nullptr; HBITMAP bitmap=CreateDIBSection(screen,&info,DIB_RGB_COLORS,&data,nullptr,0);
    auto old=SelectObject(dc,bitmap); Draw(dc); GdiFlush();
    BITMAPFILEHEADER file={}; file.bfType=0x4d42; file.bfOffBits=sizeof(file)+sizeof(BITMAPINFOHEADER);
    file.bfSize=file.bfOffBits+Width*Height*4;
    std::ofstream out(path,std::ios::binary); out.write(reinterpret_cast<char*>(&file),sizeof(file));
    out.write(reinterpret_cast<char*>(&info.bmiHeader),sizeof(BITMAPINFOHEADER)); out.write(static_cast<char*>(data),Width*Height*4);
    SelectObject(dc,old); DeleteObject(bitmap); DeleteDC(dc); ReleaseDC(nullptr,screen);
}
static LRESULT CALLBACK WindowProc(HWND window,UINT message,WPARAM key,LPARAM param) {
    switch(message) {
        case WM_ERASEBKGND:return 1;
        case WM_PAINT: {
            PAINTSTRUCT paint; HDC dc=BeginPaint(window,&paint);
            HDC memory=CreateCompatibleDC(dc); HBITMAP buffer=CreateCompatibleBitmap(dc,Width,Height);
            auto old=SelectObject(memory,buffer); Draw(memory);
            BitBlt(dc,0,0,Width,Height,memory,0,0,SRCCOPY);
            SelectObject(memory,old); DeleteObject(buffer); DeleteDC(memory); EndPaint(window,&paint); return 0;
        }
        case WM_KEYDOWN:
            if(key==VK_F2) { Simulator::boop=true; return 0; }
            if(!(param & (1L<<30))) {
                if(key==VK_F3) { audioEnabled=!audioEnabled; Simulator::audioLevel=audioEnabled ? 0.65f : 0; }
                else Key(key,true);
            }
            return 0;
        case WM_KEYUP:
            if(key==VK_F2) Simulator::boop=false; else Key(key,false); return 0;
        case WM_CHAR:
            if(Simulator::textPress && key>=8 && key<=126) Simulator::textPress(int(key)); return 0;
        case WM_MOUSEMOVE: {
            int y=GET_Y_LPARAM(param);
            if(previousMouseY>=0) Simulator::mouseY+=y-previousMouseY;
            previousMouseY=y; Simulator::mouseChanged=true; return 0;
        }
        case WM_LBUTTONDOWN:
            Simulator::mouseButtons=1; Simulator::mouseChanged=true; SetCapture(window); return 0;
        case WM_LBUTTONUP:
            Simulator::mouseButtons=0; Simulator::mouseChanged=true; ReleaseCapture(); return 0;
        case WM_RBUTTONDOWN:Simulator::boop=true; Simulator::mouseButtons|=2; Simulator::mouseChanged=true; SetCapture(window); return 0;
        case WM_RBUTTONUP:Simulator::boop=false; Simulator::mouseButtons&=~2; Simulator::mouseChanged=true; ReleaseCapture(); return 0;
        case WM_MOUSEWHEEL:
            Simulator::audioLevel=constrain(Simulator::audioLevel+GET_WHEEL_DELTA_WPARAM(key)/1200.0f,0.0f,1.0f);
            audioEnabled=Simulator::audioLevel>0; return 0;
        case WM_KILLFOCUS:
            Simulator::boop=false; Simulator::mouseButtons=0; Simulator::mouseChanged=true; previousMouseY=-1;
            if(Simulator::rawRelease) { Simulator::rawRelease(0x05); Simulator::rawRelease(0x10); } return 0;
        case WM_DESTROY:running=false; PostQuitMessage(0); return 0;
    }
    return DefWindowProcA(window,message,key,param);
}
static void Frames(int n) { for(int i=0;i<n;++i) { Simulator::simulatedMicros+=16667; Tick(); } }
static void Press(WPARAM key) { Key(key,true); Frames(2); Key(key,false); }
static int SelfTest() {
    std::ofstream report("self-test.txt");
    auto check=[&](bool ok,const char* label) { report<<(ok ? "PASS " : "FAIL ")<<label<<"\n"; report.flush(); if(!ok) throw std::runtime_error(label); };
    try {
        Frames(360);
        Key('S',true); Frames(90);
        check(SaabStartup::Instance().Active(),"S starts the Saab HUD sequence");
        uint32_t oledFramesBefore=Simulator::oledFrames;
        Screenshot("simulator-saab-startup-scan.bmp");
        auto startupHeight=[]() {
            int first=32,last=-1;
            for (int y=0;y<32;++y) for (int x=0;x<51;++x)
                if (SaabStartup::Instance().Pixel(x,y).G) { first=min(first,y); last=max(last,y); }
            return last-first+1;
        };
        Key('S',true); Frames(30);
        check(Simulator::oledFrames-oledFramesBefore==30,"Saab startup refreshes OLED every 60 Hz frame");
        int narrowLogo=startupHeight();
        Screenshot("simulator-saab-unfold-early.bmp");
        Frames(40); int mediumLogo=startupHeight();
        bool hasSubpixelCoverage=false;
        for (int y=0;y<32;++y) for (int x=0;x<51;++x) {
            uint8_t g=SaabStartup::Instance().Pixel(x,y).G;
            hasSubpixelCoverage |= g>0 && g<255;
        }
        check(hasSubpixelCoverage,"Saab movement blends between LED rows instead of snapping");
        Screenshot("simulator-saab-unfold-middle.bmp");
        Frames(40); int expandedLogo=startupHeight();
        Screenshot("simulator-saab-unfold-late.bmp");
        check(narrowLogo<mediumLogo && mediumLogo<expandedLogo,
            "Saab scan line gradually unfolds the full logo and wordmark");
        bool continuousFrame=true;
        for (int frame=0;frame<40;++frame) {
            Frames(1);
            int topLight=0,bottomLight=0;
            for (int y=0;y<6;++y) topLight+=SaabStartup::Instance().Pixel(4,y).G;
            for (int y=26;y<32;++y) bottomLight+=SaabStartup::Instance().Pixel(4,y).G;
            continuousFrame &= topLight>=200 && bottomLight>=200;
        }
        check(continuousFrame,"Saab reveal lines remain lit as the corner frame forms");
        check(std::any_of(std::begin(Simulator::panels),std::end(Simulator::panels),[](rgb24 c){return c.green==255 && c.red==0;}),
            "Saab startup renders green logo on the panels");
        Screenshot("simulator-saab-startup-logo.bmp");
        Frames(100); Screenshot("simulator-saab-startup-brackets.bmp");
        Frames(90);
        check(!SaabStartup::Instance().Active(),"Saab startup finishes once despite held S");
        Key('S',false);
        check(Menu::GetFaceState()==0 && !Games::Instance().Active(),"Saab startup preserves the selected face and activity");
        uint8_t originalOLED[sizeof(Simulator::oled)];
        memcpy(originalOLED,Simulator::oled,sizeof(originalOLED));
        project.ToggleOLEDMirror();
        bool reflectionCorrect=true;
        for (int y=0;y<64;++y) for (int x=0;x<128;++x)
            reflectionCorrect &= Simulator::oled[y*128+x]==originalOLED[(63-y)*128+x];
        check(reflectionCorrect && project.OLEDMirrored(),"OLED mirror reflects the entire display vertically");
        project.ToggleOLEDMirror();
        check(memcmp(originalOLED,Simulator::oled,sizeof(originalOLED))==0,"OLED mirror round trip restores every pixel");
        Key('M',true); Frames(1); Key('M',true); Frames(1);
        check(project.OLEDMirrored() && EEPROM.read(67)==1,"M saves mirror preference and ignores held-key repeats");
        Screenshot("simulator-oled-mirrored.bmp");
        Key('M',false); Press('M');
        check(!project.OLEDMirrored() && EEPROM.read(67)==0,"M toggles OLED mirroring off");
        Press('D');
        check(project.FanPWM()==128 && project.ExternalFanPWM()==128 && Menu::GetDefogMode()==1,"D cycles OFF to ON at 50 percent for both fans");
        Screenshot("simulator-fan-on.bmp");
        Key('D',true); Frames(1); Key('D',true); Frames(1);
        check(project.FanPWM()==255 && project.ExternalFanPWM()==255 && Menu::GetDefogMode()==2,"held D advances only once from ON to MAX");
        Key('D',false); Screenshot("simulator-fan-max.bmp");
        RGBColor maxLabel(0,0,0);
        check(FanIndicator::Instance().Pixel(33,24,maxLabel),"MAX label renders its X");
        Press('D');
        check(project.FanPWM()==0 && project.ExternalFanPWM()==0 && Menu::GetDefogMode()==0,"D cycles MAX to OFF for both fans");
        Frames(20); Screenshot("simulator-fan-off.bmp");
        check(FanIndicator::Instance().Active(),"fan toggle shows defrost status overlay");
        check(std::any_of(std::begin(Simulator::panels),std::end(Simulator::panels),[](rgb24 c){return c.red==255 && c.green==230 && c.blue==0;}),
            "yellow defrost symbol renders on the visor");
        RGBColor indicatorPixel(3,4,5);
        check(!FanIndicator::Instance().Pixel(10,1,indicatorPixel) && indicatorPixel.R==3,
            "defrost icon background stays transparent");
        check(FanIndicator::Instance().Pixel(33,24,indicatorPixel),"OFF label includes the second F");
        Frames(68);
        indicatorPixel=RGBColor(10,20,100);
        FanIndicator::Instance().Pixel(33,24,indicatorPixel);
        uint8_t halfwayBlue=indicatorPixel.B;
        check(indicatorPixel.R>10 && indicatorPixel.R<255 && halfwayBlue>0 && halfwayBlue<100,
            "defrost icon and text fade into the underlying scene");
        Frames(10);
        indicatorPixel=RGBColor(10,20,100);
        FanIndicator::Instance().Pixel(33,24,indicatorPixel);
        check(indicatorPixel.B>halfwayBlue,"defrost overlay becomes more transparent as it fades");
        Frames(42); check(!FanIndicator::Instance().Active(),"defrost status overlay clears without blocking");
        auto rightClick=[]() {
            Simulator::mouseButtons|=2; Simulator::mouseChanged=true; Frames(1);
            Simulator::mouseButtons&=~2; Simulator::mouseChanged=true; Frames(1);
        };
        rightClick(); rightClick();
        check(project.FanPWM()==0,"two right-clicks do not toggle defrost");
        rightClick();
        check(project.FanPWM()==128 && project.ExternalFanPWM()==128 && FanIndicator::Instance().Active(),"three right-clicks select ON at 50 percent");
        Simulator::mouseButtons|=2; Simulator::mouseChanged=true; Frames(30);
        check(project.FanPWM()==128,"holding right mouse does not repeat defrost");
        Simulator::mouseButtons&=~2; Simulator::mouseChanged=true; Frames(60);
        rightClick(); Frames(60); rightClick();
        check(project.FanPWM()==128,"spaced right-clicks do not form a triple click");
        Frames(60); rightClick(); rightClick(); rightClick();
        check(project.FanPWM()==255 && project.ExternalFanPWM()==255,"another triple right-click selects MAX");
        rightClick(); rightClick(); rightClick();
        check(project.FanPWM()==0 && project.ExternalFanPWM()==0,"third triple right-click cycles MAX to OFF");
        Frames(120);
        check(std::any_of(std::begin(Simulator::panels),std::end(Simulator::panels),[](rgb24 c){return c.red||c.green||c.blue;}),"face renderer produces pixels");
        check(std::any_of(std::begin(Simulator::oled),std::end(Simulator::oled),[](uint8_t c){return c!=0;}),"OLED renders firmware HUD");
        Screenshot("simulator-face.bmp");
        Press('R'); Frames(60);
        check(project.MatrixEnabled(),"R enables Matrix face effect");
        Screenshot("simulator-matrix.bmp");
        Key('R',true); Frames(1); Key('R',true); Frames(1);
        check(!project.MatrixEnabled(),"held R does not repeatedly toggle Matrix");
        Key('R',false);
        for(int i=0;i<6;++i) { Press(VK_RIGHT); Frames(10); }
        check(Menu::GetFaceState()==6,"Wavy face is selectable");
        Frames(120); Screenshot("simulator-wavy.bmp");
        bool wavyNeverBlinks = true;
        for(int i=0;i<600;++i) { Frames(1); wavyNeverBlinks &= project.WavyEyeIsOpen(); }
        check(wavyNeverBlinks,"Wavy eye stays open through the blink cycle");
        Menu::SetUseMicrophone(1); Simulator::audioLevel=0.9f; Frames(120);
        check(project.MouthIsStill(),"Wavy ignores microphone mouth animation");
        Menu::SetUseBoopSensor(1);
        Simulator::boop=true; Frames(60);
        check(project.WavyEyeIsOpen(),"Wavy ignores the enabled boop sensor");
        Simulator::boop=false; Frames(2);
        Press(VK_RIGHT); Frames(10);
        check(Menu::GetFaceState()==7,"Tongue face is selectable");
        Frames(180); Screenshot("simulator-tongue.bmp");
        check(project.TongueEyeIsOpen(),"Tongue X eye stays open");
        check(project.MouthIsStill(),"Tongue ignores microphone mouth animation");
        Simulator::boop=true; Frames(60);
        check(project.TongueEyeIsOpen(),"Tongue ignores the enabled boop sensor");
        Simulator::boop=false; Frames(2);
        Press('R'); Frames(60); Screenshot("simulator-tongue-matrix.bmp"); Press('R');
        Press(VK_RIGHT); Frames(120);
        check(Menu::GetFaceState()==0,"face selection wraps through all eight faces");
        check(project.BaseTopologyRestored(),"leaving Tongue restores the normal face mesh");
        check(!project.MouthIsStill(),"microphone mouth animation resumes on the default face");
        Simulator::audioLevel=0;
        Press(VK_RETURN); check(Menu::GetCurrentMenu()==1,"Enter advances firmware settings");
        for(int i=0;i<12;++i) Press(VK_RETURN);
        check(Menu::GetCurrentMenu()==0,"settings navigation wraps to faces");
        Press(VK_UP); Frames(30); check(Games::Instance().Active(),"Up opens activity picker"); Screenshot("simulator-menu.bmp");
        auto checkMenuPreview=[&]() {
            int lit=0, filtered=0;
            for (int y=0;y<32;++y) for (int x=0;x<51;++x) {
                RGBColor preview=Games::Instance().PreviewPixel(x,y);
                RGBColor panel=Games::Instance().Pixel(x,y);
                bool on=preview.R || preview.G || preview.B;
                lit+=on;
                filtered+=!on && (panel.R || panel.G || panel.B);
            }
            check(lit>50 && lit<51*32/2 && filtered>500,"OLED menu preview retains text without a white backdrop");
        };
        checkMenuPreview();
        Press(VK_RETURN); Press(VK_SPACE); Frames(90); Screenshot("simulator-slots.bmp");
        Frames(240);
        int spinsSinceWin=1, slotWins=0;
        bool validIntervals=true, validSymbols=true;
        for (int spin=0;spin<40;++spin) {
            Press(VK_SPACE);
            // Repeated presses during an animation must not count as new spins.
            Press(VK_SPACE); Frames(300);
            ++spinsSinceWin;
            validSymbols &= !Games::Instance().SlotsSpinning()
                && Games::Instance().SlotsWon()==Games::Instance().SlotsMatch();
            if (Games::Instance().SlotsWon()) {
                validIntervals &= spinsSinceWin>=3 && spinsSinceWin<=5;
                ++slotWins; spinsSinceWin=0;
            } else validIntervals &= spinsSinceWin<5;
        }
        check(validIntervals && slotWins>=8,"Slots wins every three to five completed spins");
        check(validSymbols,"Slots reel symbols agree with every win and loss");
        Press(VK_UP); Press(VK_RIGHT); Press(VK_RETURN);
        Simulator::mouseY=24; Simulator::mouseButtons=1; Simulator::mouseChanged=true;
        Frames(2); Simulator::mouseButtons=0; Simulator::mouseChanged=true; Frames(60);
        Screenshot("simulator-pong.bmp"); Press(VK_UP);
        Press(VK_LEFT); // return to first entry before opening Movies
        Press(VK_RIGHT); Press(VK_RIGHT); Press(VK_RETURN); Frames(20);
        checkMenuPreview();
        for(int i=0;i<Movies::Count;++i) {
            Press(VK_RETURN); Frames(20);
            check(Movies::Count == 1 && strcmp(Movies::Name(i),"DVD")==0,
                "DVD is the only movie");
            check(Games::Instance().DVDActive(),"DVD playback uses the mesh renderer");
            rgb24 dvdBefore[4096];
            memcpy(dvdBefore,Simulator::panels,sizeof(dvdBefore));
            Frames(60);
            int movingPixels=0,litPixels[2]={0,0};
            for (int pixel=0;pixel<4096;++pixel) {
                auto color=Simulator::panels[pixel];
                auto before=dvdBefore[pixel];
                if (color.red!=before.red || color.green!=before.green || color.blue!=before.blue) ++movingPixels;
                if (color.red || color.green || color.blue) ++litPixels[pixel/2048];
            }
            check(movingPixels>20 && litPixels[0]>20 && litPixels[1]>20,
                "DVD moves and renders on both panels");
            Press(VK_RIGHT);
            check(Games::Instance().DVDActive(),"Right wraps to DVD during playback");
            Press(VK_LEFT);
            check(Games::Instance().DVDActive(),"Left wraps to DVD during playback");
        }
        check(Games::Instance().Active(),"every movie selection and playback wraps safely");
        Screenshot("simulator-movies.bmp");
        Press(VK_UP); Press(VK_UP); // movie picker -> activities
        Press(VK_RIGHT); Press(VK_RETURN); // Text
        Press('D');
        check(project.FanPWM()==0 && !FanIndicator::Instance().Active(),"typing D leaves fans and status overlay unchanged");
        Press('M'); check(!project.OLEDMirrored(),"typing M does not mirror the OLED");
        Press('S'); check(!SaabStartup::Instance().Active(),"typing S does not start the Saab sequence");
        for(char c:std::string("HELLO WINDOWS")) Simulator::textPress(c);
        Simulator::textPress(13); Frames(90); Screenshot("simulator-text.bmp");
        Press(VK_UP); Press(VK_RIGHT); Press(VK_RETURN); Frames(30); Press(VK_SPACE); Frames(30); // Tetris
        Press(VK_UP); Press(VK_RIGHT); Press(VK_RETURN); Press(VK_SPACE); Frames(90); // Flappy
        Press(VK_UP); Press(VK_RIGHT); Press(VK_RETURN); Frames(5);
        check(Games::Instance().DinoActive(),"Dino launches through shared keyboard path");
        Press('D'); check(project.FanPWM()==128 && project.ExternalFanPWM()==128,"D updates fans during fast-canvas games");
        Press('D'); Press('D'); Frames(120);
        auto dinoTop=[]() {
            for(int y=0;y<28;++y) for(int x=3;x<15;++x) {
                RGBColor c=Games::Instance().Pixel(x,y);
                if(c.R==225 && c.G==225 && c.B==225) return y;
            }
            return 28;
        };
        int standing=dinoTop();
        Simulator::boop=true; Frames(8);
        check(dinoTop()<standing,"boop starts Dino and jumps"); Screenshot("simulator-dino.bmp");
        Frames(60); check(dinoTop()==standing,"held boop does not repeat jumps");
        Simulator::boop=false; Frames(2);
        Press(VK_UP); Press(VK_RIGHT); Press(VK_RETURN); Frames(180); Screenshot("simulator-merge.bmp");
        Press('B'); check(Games::Instance().BSODActive(),"B opens blue screen"); Press('B');
        check(!Games::Instance().BSODActive(),"B closes blue screen");
        Press(VK_UP); Press(VK_RIGHT); Press(VK_RETURN); Frames(5);
        Press(VK_RIGHT); Frames(60);
        check(ColorPicker::Instance().Choice(ColorPicker::Antenna)==1,"Colors menu changes antenna body independently");
        Press(VK_RETURN);
        for (int i=0;i<4;++i) Press(VK_RIGHT);
        Frames(60);
        check(ColorPicker::Instance().Choice(ColorPicker::End)==4,"Colors menu changes antenna end independently");
        check((Simulator::antenna[0]&0xff0000)!=0 && (Simulator::antenna[0]&0xffff)==0
            && (Simulator::antenna[4]&0xff00)!=0 && (Simulator::antenna[4]&0xff00ff)==0,
            "antenna body is red and end is green after fading");
        Press(VK_RETURN);
        for (int i=0;i<6;++i) Press(VK_RIGHT);
        check(ColorPicker::Instance().Choice(ColorPicker::Face)==6 && EEPROM.read(66)==6,
            "Colors menu saves face color separately");
        Screenshot("simulator-colors.bmp");
        Press(VK_UP); Press(VK_UP); Frames(60);
        check(std::any_of(std::begin(Simulator::panels),std::end(Simulator::panels),[](rgb24 c){return c.blue>100 && c.red==0 && c.green==0;}),
            "selected face color renders after leaving Colors");
        for (int target=0;target<3;++target)
            while (ColorPicker::Instance().Choice(target)) ColorPicker::Instance().Change(target,-1);
        Frames(60);
        report<<"All simulator smoke checks passed.\n"; return 0;
    } catch(const std::exception& error) { report<<error.what()<<"\n"; return 1; }
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR args,int show) {
    bool test=strstr(args,"--self-test")!=nullptr;
    Simulator::deterministic=test;
    char executable[MAX_PATH]; GetModuleFileNameA(nullptr,executable,MAX_PATH);
    std::string settings=executable; settings=settings.substr(0,settings.find_last_of("\\/"))+"/simulator-settings.bin";
    if(!test) {
        std::ifstream saved(settings,std::ios::binary);
        uint8_t bytes[sizeof(EEPROM.data)];
        if(saved.read(reinterpret_cast<char*>(bytes),sizeof(bytes))) memcpy(EEPROM.data,bytes,sizeof(bytes));
    }
    ButtonHandler::BeginUSB(); project.Initialize();
    if(test) return SelfTest();
    timeBeginPeriod(1);
    WNDCLASSA cls={}; cls.lpfnWndProc=WindowProc; cls.hInstance=instance;
    cls.lpszClassName="ProtoTracerSimulator"; cls.hCursor=LoadCursor(nullptr,IDC_ARROW); RegisterClassA(&cls);
    RECT rect={0,0,Width,Height}; DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    AdjustWindowRect(&rect,style,FALSE);
    HWND window=CreateWindowA(cls.lpszClassName,"ProtoTracer Simulator",style,CW_USEDEFAULT,CW_USEDEFAULT,
        rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);
    if(!window) return 1;
    ShowWindow(window,show);
    auto next=std::chrono::steady_clock::now();
    while(running) {
        MSG message;
        while(PeekMessage(&message,nullptr,0,0,PM_REMOVE)) { TranslateMessage(&message); DispatchMessage(&message); }
        if(!running) break;
        auto start=std::chrono::steady_clock::now();
        Tick();
        frameMs=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        InvalidateRect(window,nullptr,FALSE);
        next+=std::chrono::microseconds(16667);
        if(next<start) next=std::chrono::steady_clock::now();
        std::this_thread::sleep_until(next);
    }
    std::ofstream saved(settings,std::ios::binary); saved.write(reinterpret_cast<char*>(EEPROM.data),sizeof(EEPROM.data));
    timeEndPeriod(1); return 0;
}
