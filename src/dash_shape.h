// The shape of each bike's instruments, shared by the 3D housing (models.mm) and the face drawn on it (hud_dash.h).
// Units are those of the display: x to the right, y down, from its middle. One unit is about 0.7 mm.
#pragma once
struct DashShape {
    int pods;          // 0 = one flat screen; 1 = one round clock; 2 = two round clocks side by side
    float w, h;        // outer size of a screen, or of the whole pair of clocks
    float r, dx;       // radius of a round clock, and how far left and right of the middle the two stand
};
// bikes in the order of bikes.mm: naked, sport, cruiser, scrambler, nineteen, supermoto, bagger
inline DashShape dashShape(int bike){
    static const DashShape S[7]={ {0,470,200,0,0}, {0,480,206,0,0}, {1,248,248,124,0}, {0,420,206,0,0}, {2,436,212,106,110}, {0,280,224,0,0}, {2,480,184,90,150} };          // the bagger has a small screen between its two clocks
    return S[bike>=0&&bike<7?bike:0];
}
