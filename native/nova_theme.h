#pragma once
// Figma NOVA Dark tokens; RGB values use Win32 COLORREF byte order.
// Source: NOVA ENGINE Design System V1.0, node 2:63.
namespace novaTheme {
constexpr unsigned long color(unsigned hex){return ((hex>>16)&255)|(hex&0xff00)|((hex&255)<<16);}
constexpr auto bg=color(0x10121B),panel=color(0x181B27),raised=color(0x222638),
 border=color(0x32374A),text=color(0xEDF0FA),muted=color(0xA3ABC0),
 accent=color(0xA38CFF),primary=color(0x6948CE),selected=color(0x30264E),
 green=color(0x68D6AB),viewport=color(0x202D40),field=color(0x111420),
 disabled=color(0x656D82);
constexpr int radius=6;
}
