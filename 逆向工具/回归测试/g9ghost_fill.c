#include "g9grain.c"
int DllMain(void *h, unsigned r, void *res) { (void)h; (void)r; (void)res; return 1; }
void *memcpy(void *d, const void *s, unsigned long long n) { u8 *o=d; const u8 *i=s; while(n--) *o++=*i++; return d; }
__declspec(dllexport) void host_hal_fill(const u8 *sy,const u8 *sc,u8 *dy,u8 *dc,unsigned w,unsigned h,unsigned st,int fmt,int level,int bw,unsigned row0,unsigned H) { halation_fill(sy,sc,dy,dc,w,h,st,fmt,level,bw,row0,H); }
__declspec(dllexport) void host_glow_fill(const u8 *sy,const u8 *sc,u8 *dy,u8 *dc,unsigned w,unsigned h,unsigned st,int fmt,int level,int bw,unsigned row0,unsigned H) { softglow_fill(sy,sc,dy,dc,w,h,st,fmt,level,bw,row0,H); }
__declspec(dllexport) void host_set_cfg(int size, int chroma, int glow, int ga, int gr, int gd, int gw, int hal, int ha, int hr, int hd, int hc, int bw) { g9g_cfg_size=size; g9g_cfg_chroma=chroma; g9g_cfg_glow=glow; g9g_cfg_glow_amt=ga; g9g_cfg_glow_range=gr; g9g_cfg_glow_diff=gd; g9g_cfg_glow_warm=gw; g9g_cfg_hal=hal; g9g_cfg_hal_amt=ha; g9g_cfg_hal_range=hr; g9g_cfg_hal_diff=hd; g9g_cfg_hal_col=hc; g9g_cfg_bw_hint=bw; }
__declspec(dllexport) int host_band(const u8 *s, u8 *d, unsigned w, unsigned h, unsigned st, int level, int cls, unsigned seed, unsigned step) { return g9g_band_step(s,d,w,h,st,level,cls,seed,step); }
