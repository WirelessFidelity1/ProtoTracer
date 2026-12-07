// Keep the large face update routine in flash to leave RAM1 for the stack.
#include <Arduino.h>
#if defined(PROJECT_PROTOGEN_HUB75)
#include "../Protogen/ProtogenHUB75Project.h"
#include "../../ExternalDevices/InputDevices/Menu/SaabStartup.h"

FLASHMEM __attribute__((noinline)) void ProtogenHUB75Project::Update(float ratio) {
    if (ButtonHandler::GetSPressed()) SaabStartup::Instance().Start();
    if (ButtonHandler::GetMPressed()) ToggleOLEDMirror();
    bool defrostKey=ButtonHandler::GetDPressed();
    bool defrostMouse=ButtonHandler::GetRightTriplePressed();
    if (defrostKey || defrostMouse) {
        Menu::ToggleFans();
        FanIndicator::Instance().Start(Menu::GetDefogMode());
    }
    UpdateFans();

    if (ButtonHandler::GetRPressed() && !Games::Instance().Active()) matrixEnabled = !matrixEnabled;
    uint8_t mode = Menu::GetFaceState();//change by button press

    controller.SetBrightness(Menu::GetBrightness());
    controller.SetAccentBrightness(Menu::GetAccentBrightness());

    if (SaabStartup::Instance().Active()) {
        SaabStartup::Instance().Update();
        UpdateBoopSensor();
        UpdateAntenna();
        return;
    }

    if (Games::Instance().FastCanvasActive()) {
        Menu::Update(ratio);
        Games::Instance().UpdateBoop(UpdateBoopSensor());
        UpdateAntenna();
        UpdateDVD(false);
        return;
    }

    if (IsDVDVisible()) {
        Menu::Update(ratio);
        UpdateAntenna();
        UpdateDVD(true);
        pM.GetObject()->Disable();
        deltaDisplayBackground.GetObject()->Disable();
        return;
    }

    pM.Reset();
    wavySelected = false;
    tongueSelected = false;

#ifdef MORSEBUTTON
    SelectFaceFromMorse(mode);
#else
    SelectFace(mode);
#endif

    UpdateFace(ratio);
    static SimpleMaterial pickedFace(RGBColor(255,255,255));
    auto& picker=ColorPicker::Instance();
    pickedFace.SetRGB(picker.Color(ColorPicker::Face));
    pM.GetObject()->SetMaterial(picker.Choice(ColorPicker::Face) ? &pickedFace : GetFaceMaterial());
    // The reference arrow is a fixed eye; suppress the shared blink track.
    if (wavySelected || tongueSelected) {
        pM.SetMorphWeight(NukudeFace::Blink, 0.0f);
        // Keep these fixed expressions independent of microphone animation,
        // including any speech weights left over from the previous face.
        pM.SetMorphWeight(NukudeFace::vrc_v_ee, 0.0f);
        pM.SetMorphWeight(NukudeFace::vrc_v_aa, 0.0f);
        pM.SetMorphWeight(NukudeFace::vrc_v_dd, 0.0f);
        pM.SetMorphWeight(NukudeFace::vrc_v_rr, 0.0f);
        pM.SetMorphWeight(NukudeFace::vrc_v_ch, 0.0f);
        pM.SetMorphWeight(NukudeFace::vrc_v_oh, 0.0f);
        pM.SetMorphWeight(NukudeFace::vrc_v_ss, 0.0f);
    }
    Games::Instance().UpdateBoop(Menu::UseBoopSensor() && IsBooped());

    bool showDVD = IsDVDVisible();
    UpdateDVD(showDVD);
    if (showDVD) {
        pM.GetObject()->Disable();
        deltaDisplayBackground.GetObject()->Disable();
    } else {
        pM.GetObject()->Enable();
        deltaDisplayBackground.GetObject()->Enable();
    }

    // Fit the neutral mesh separately so Wavy's different eye/mouth bounds
    // cannot stretch or skew the base nose during automatic plane fitting.
    static const uint8_t noseIndexes[8] = {0, 22, 23, 24, 25, 26, 27, 28};
    static Vector3D baseNose[8];
    if (wavySelected) {
        float wavyWeight = *pM.GetMorphWeightReference(NukudeFace::Wavy);
        pM.SetMorphWeight(NukudeFace::Wavy, 0.0f);
        pM.Update();
        AlignObjectFace(pM.GetObject(), -7.5f);
        Vector3D* neutral = pM.GetObject()->GetTriangleGroup()->GetVertices();
        for (int i = 0; i < 8; ++i) baseNose[i] = neutral[noseIndexes[i]];
        pM.SetMorphWeight(NukudeFace::Wavy, wavyWeight);
    }

    pM.Update();

    AlignObjectFace(pM.GetObject(), -7.5f);

    if (wavySelected) {
        // Keep the chevron balanced in panel space after automatic plane fitting.
        Vector3D* v = pM.GetObject()->GetTriangleGroup()->GetVertices();
        for (int i = 0; i < 8; ++i) {
            v[noseIndexes[i]].X = baseNose[i].X;
            v[noseIndexes[i]].Y = baseNose[i].Y;
        }
        float outerX = (v[1].X + v[3].X) * 0.5f;
        float innerX = (v[4].X + v[6].X) * 0.5f;
        float centerY = (v[1].Y + v[3].Y) * 0.5f;
        v[1].X = v[3].X = outerX;
        v[4].X = v[6].X = innerX;
        v[2].Y = v[5].Y = centerY;
        v[6].Y = v[1].Y;
        v[4].Y = v[3].Y;
        // A slightly larger, lower eye while retaining the balanced chevron.
        float centerX = (outerX + v[2].X) * 0.5f;
        // Expand both edges equally about each stroke's centerline.
        for (int i = 1; i <= 3; ++i) {
            int opposite = 7 - i;
            float halfThickness = (v[i].X - v[opposite].X) * 0.5f;
            v[i].X += halfThickness;
            v[opposite].X -= halfThickness;
        }
        for (int i = 1; i <= 6; ++i) {
            v[i].X = centerX - (v[i].X - centerX) * 1.15f;
            v[i].Y = centerY + (v[i].Y - centerY) * 1.15f - 6.0f;
        }
    }

    if (tongueSelected) ShapeTongue();

    pM.GetObject()->GetTransform()->SetPosition(GetWiggleOffset());
    pM.GetObject()->UpdateTransform();
}

FLASHMEM __attribute__((noinline)) void ProtogenHUB75Project::ShapeTongue() {
    ITriangleGroup* group = pM.GetObject()->GetTriangleGroup();
    Vector3D* v = group->GetVertices();
    // Work after neutral-face fitting: nose vertices and triangles stay untouched.
    float minX = v[1].X, maxX = v[1].X, minY = v[1].Y, maxY = v[1].Y;
    for (int i = 2; i <= 15; ++i) {
        minX = min(minX, v[i].X); maxX = max(maxX, v[i].X);
        minY = min(minY, v[i].Y); maxY = max(maxY, v[i].Y);
    }
    float cx = (minX+maxX)*0.5f, cy = (minY+maxY)*0.5f;
    const float eye[8][2] = {{-18,15},{-14,19},{18,-15},{14,-19},
        {-18,-15},{-14,-19},{18,15},{14,19}};
    for (int i = 0; i < 8; ++i) v[i+1] = Vector3D(cx+eye[i][0], cy+eye[i][1], 250);

    static const uint8_t mouth[18] = {16,17,18,19,20,21,29,30,31,32,33,34,35,36,37,38,39,40};
    float left = v[16].X, right = left;
    for (uint8_t i : mouth) { left = min(left,v[i].X); right = max(right,v[i].X); }
    float width = right-left;
    float tongueX = left+width*0.35f;
    float lip = 26.0f, bottom = 4.0f;
    // Six outer and six inner points form an open U, with a dark interior.
    const float outline[12][2] = {{-17,0},{-15,-14},{-8,-22},{8,-22},{15,-14},{17,0},
        {-11,0},{-9,-11},{-5,-16},{5,-16},{9,-11},{11,0}};
    for (int i=0;i<12;++i) v[mouth[i]] = Vector3D(tongueX+outline[i][0], lip+outline[i][1],250);
    // Thin smile line joins the tongue's upper edge.
    v[mouth[12]] = Vector3D(left,lip+6,250);
    v[mouth[13]] = Vector3D(right,lip-2,250);
    v[mouth[14]] = Vector3D(right,lip-5,250);
    v[mouth[15]] = Vector3D(left,lip+3,250);
    // Short central tongue crease, separate from the surrounding outline.
    v[9] = Vector3D(tongueX-2,lip-5,250);
    v[10] = Vector3D(tongueX+1,lip-5,250);
    v[11] = Vector3D(tongueX+3,bottom+9,250);
    v[12] = Vector3D(tongueX,bottom+9,250);
    Triangle3D* triangles = group->GetTriangles();
    int slot = 0;
    auto triangle = [&](int a,int b,int c) {
        triangles[slot].p1=&v[a]; triangles[slot].p2=&v[b]; triangles[slot].p3=&v[c]; ++slot;
    };
    // Retain exactly the original nose triangles before replacing the other parts.
    const IndexGroup* original = group->GetIndexGroup();
    for (int t=0;t<group->GetTriangleCount();++t) {
        const auto& ix=original[t];
        auto nose=[](unsigned int i) { return i==0 || (i>=22 && i<=28); };
        if (nose(ix.A) && nose(ix.B) && nose(ix.C)) triangle(ix.A,ix.B,ix.C);
    }
    triangle(1,2,3); triangle(1,3,4); triangle(5,6,7); triangle(5,7,8);
    for (int i=0;i<5;++i) {
        triangle(mouth[i],mouth[i+1],mouth[i+6]);
        triangle(mouth[i+1],mouth[i+7],mouth[i+6]);
    }
    triangle(mouth[12],mouth[13],mouth[14]); triangle(mouth[12],mouth[14],mouth[15]);
    triangle(9,10,11); triangle(9,11,12);
    while (slot<group->GetTriangleCount()) triangle(53,53,53);
}

FLASHMEM __attribute__((noinline)) void ProtogenHUB75Project::ApplyMatrix() {
    if (!matrixEnabled || Games::Instance().Active()) return;
    // Do not recolor the settings menu while it slides across the face.
    if (Menu::GetPosition().Y < 96.0f) return;
    IPixelGroup* pixels = cameras.GetMainPixelGroup();
    uint32_t tick = millis() / 70u;
    for (int y = 0; y < 32; ++y) for (int x = 0; x < 64; ++x) {
        RGBColor* pixel = pixels->GetColor((31-y)*64+x);
        bool face = pixel->R || pixel->G || pixel->B;
        uint32_t column = x / 4;
        uint32_t seed = column * 1103515245u + 12345u;
        int head = (tick / (1u + ((seed >> 8) & 1u)) + (seed >> 16)) % 48;
        int age = (head - y + 48) % 48;
        // Small changing glyph fragments, with a bright head and fading trail.
        uint32_t glyph = seed ^ ((tick / 4 + y / 4) * 2654435761u);
        bool ink = (x % 4 != 3) && (y % 4 != 3) && ((glyph >> ((y%4)*3+x%4)) & 1u);
        int rain = age < 14 && ink ? (14-age)*15 : 0;
        // Keep the face fully lit; rain adds pale highlights instead of shading it.
        if (face) *pixel = RGBColor(rain/2, 255, rain/2);
        else *pixel = RGBColor(0, rain/4, 0);
    }
}
#endif
