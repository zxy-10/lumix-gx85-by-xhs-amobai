#include "g9grain.h"
int DllMain(void *h, unsigned r, void *res) { (void)h; (void)r; (void)res; return 1; }
typedef unsigned char u8;
void *memcpy(void *d, const void *s, unsigned long long n) { u8 *o=d; const u8 *i=s; while(n--) *o++=*i++; return d; }
__declspec(dllexport) int host_band(const u8 *s, u8 *d, unsigned w, unsigned h, unsigned st, int level, int cls, unsigned seed, unsigned step) { return g9g_band_step(s,d,w,h,st,level,cls,seed,step); }
__declspec(dllexport) void host_chroma(const u8 *sy, const u8 *sc, u8 *dc, unsigned w, unsigned h, unsigned st, int fmt, int level, int cls, unsigned seed) { g9g_chroma_band(sy,sc,dc,w,h,st,fmt,level,cls,seed); }
__declspec(dllexport) void host_hal(const u8 *sy, const u8 *sc, u8 *dy, u8 *dc, unsigned w, unsigned h, unsigned st, int fmt, int level, int bw, unsigned row0, unsigned H) { g9g_halation_band(sy,sc,dy,dc,w,h,st,fmt,level,bw,row0,H); }
__declspec(dllexport) void host_glow(const u8 *sy, const u8 *sc, u8 *dy, u8 *dc, unsigned w, unsigned h, unsigned st, int fmt, int level, int bw, unsigned row0, unsigned H) { g9g_softglow_band(sy,sc,dy,dc,w,h,st,fmt,level,bw,row0,H); }
__declspec(dllexport) void host_stamp(u8 *dy, u8 *dc, unsigned w, unsigned h, unsigned st, int fmt, unsigned W, unsigned H, unsigned row0, int style, int yr, int mon, int day) { g9g_stamp_band(dy,dc,w,h,st,fmt,W,H,row0,style,yr,mon,day); }
__declspec(dllexport) void host_set_cfg(int size, int chroma, int glow, int ga, int gr, int gd, int gw, int hal, int ha, int hr, int hd, int hc, int bw) { g9g_cfg_size=size; g9g_cfg_chroma=chroma; g9g_cfg_glow=glow; g9g_cfg_glow_amt=ga; g9g_cfg_glow_range=gr; g9g_cfg_glow_diff=gd; g9g_cfg_glow_warm=gw; g9g_cfg_hal=hal; g9g_cfg_hal_amt=ha; g9g_cfg_hal_range=hr; g9g_cfg_hal_diff=hd; g9g_cfg_hal_col=hc; g9g_cfg_bw_hint=bw; }
