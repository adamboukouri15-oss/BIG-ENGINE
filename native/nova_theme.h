#pragma once
// NOVA Studio Figma V9.4.1, frame 1:2; Win32 COLORREF byte order.
namespace novaTheme {
constexpr unsigned long color(unsigned hex){return ((hex>>16)&255)|(hex&0xff00)|((hex&255)<<16);}
constexpr auto bg=color(0x101318),panel=color(0x171B22),raised=color(0x212730),
 border=color(0x303844),text=color(0xE8EDF4),muted=color(0x9AA8BA),
 accent=color(0x64B5FF),primary=color(0x1767CB),selected=color(0x233B55),
 green=color(0x5AD4A4),viewport=color(0x1C2634),field=color(0x11151B),
 disabled=color(0x657184);
constexpr int radius=5;
}
