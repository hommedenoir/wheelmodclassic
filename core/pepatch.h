/* pepatch: adds an import of the mod DLL to a 32-bit Windows exe image.
   Portable C (no OS calls) so it can be tested on any machine. */
#ifndef PEPATCH_H
#define PEPATCH_H
#include <stddef.h>
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;

/* WM_DLL_NAME comes from the game's patcher_cfg.h (e.g. "WheelModSA.dll") */
#ifndef WM_DLL_NAME
#error "define WM_DLL_NAME (include the game's patcher_cfg.h first)"
#endif
#define WM_FUNC_NAME  "WheelMod_Init"
#define WM_SECT_NAME  ".wheelmd"

enum { WM_OK = 0, WM_ALREADY = 1, WM_ERR = -1 };

/* Copy-protected exe (SafeDisc: sections "stxt...", SecuROM: ".securom" or ".cms_t"/".cms_d"): must NOT be edited.
   Returns 0 = no protection found, 1 = SafeDisc, 2 = SecuROM. */
int wm_protection(const u8 *img, size_t len);
/* Returns 1 if the image already carries our section. */
int wm_is_patched(const u8 *img, size_t len);
/* Builds a patched copy in out (caller provides a buffer of len + 0x2000 bytes).
   *outlen gets the new size. msg gets a short English reason on error. */
int wm_patch(const u8 *img, size_t len, u8 *out, size_t *outlen, char *msg, size_t msgsz);
#endif
