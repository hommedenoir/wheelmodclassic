#!/bin/sh
# Builds WheelMod Classic (32-bit Windows) with clang + lld-link, no Windows SDK needed.
#   ./build.sh sa        -> bin/sa/WheelModSA.dll + WheelModSA-Patcher.exe   (also: vc, iii, gta2)
#   ./build.sh linktest  -> builds the core with a stub game layer (checks that everything links)
set -e
cd "$(dirname "$0")"
G=${1:?usage: build.sh sa|vc|iii|gta2|linktest}
T="-target i686-pc-windows-msvc -O2 -ffreestanding -fno-builtin -fno-stack-protector -mno-sse -mstack-probe-size=1000000 -Wall -Wno-unused-function"
O=obj/$G; B=bin/$G; mkdir -p $O $B
for d in kernel32 winmm user32 ole32; do llvm-dlltool -m i386 -d core/$d.def -l $O/$d.lib -k; done
if [ "$G" = linktest ]; then GD=games/sa; GAME="tests/stub_game.c games/sa/info.c"; NAME=WheelModLinkTest
else GD=games/$G; GAME="$GD/game.c $GD/info.c"; NAME=$(sed -n 's/.*WM_DLL_NAME "\(.*\)\.dll".*/\1/p' $GD/patcher_cfg.h)
  [ -f $GD/game.c ] || { echo "No game layer yet for $G (games/$G/game.c) - building only the patcher"; GAME=; }; fi
OBJS=
for f in core/mod.c core/input.c core/actions.c core/gearbox.c core/forcemodel.c core/ffb.c core/devpolicy.c core/proxy.c core/crt.c $GAME; do
  o=$O/$(echo $f | tr / _).o; clang $T -I$GD -Icore -c $f -o $o; OBJS="$OBJS $o"; done
clang $T -I$GD -Icore -include $GD/patcher_cfg.h -c core/pepatch.c -o $O/pepatch.o
clang $T -I$GD -Icore -c core/patcher.c -o $O/patcher.o
res/mkres.sh $O/patcher.res $NAME-Patcher.exe "$NAME installer (adds the wheel mod to the game, or removes it)" 1
lld-link /nologo /subsystem:console /entry:start /nodefaultlib /safeseh:no /manifest:no /out:$B/$NAME-Patcher.exe $O/patcher.res $O/patcher.o $O/pepatch.o $O/core_crt.c.o $O/kernel32.lib
if [ -n "$GAME" ]; then
  case $G in iii) GT="GTA III";; vc) GT="GTA Vice City";; sa) GT="GTA San Andreas";; gta2) GT="GTA 2";; *) GT="GTA";; esac
  res/mkres.sh $O/dll.res $NAME.dll "$NAME - steering wheel, pedals and force feedback for $GT" 2
  lld-link /nologo /dll /manifest:no /entry:DllMain /nodefaultlib /safeseh:no /export:WheelMod_Init=_WheelMod_Init@0 \
    /export:DirectInput8Create=_DirectInput8Create@20 /export:DllCanUnloadNow=_DllCanUnloadNow@0 /export:DllGetClassObject=_DllGetClassObject@12 \
    /export:DllRegisterServer=_DllRegisterServer@0 /export:DllUnregisterServer=_DllUnregisterServer@0 /export:GetdfDIJoystick=_GetdfDIJoystick@0 \
    /out:$B/$NAME.dll $O/dll.res $OBJS $O/kernel32.lib $O/winmm.lib $O/user32.lib $O/ole32.lib
fi
# force feedback helper (same for every game)
clang $T -Icore -c core/ffbhelper.c -o $O/ffbhelper.o
res/mkres.sh $O/ffb.res WheelModFFB.exe "WheelMod force feedback helper (runs while the game runs)" 1
lld-link /nologo /subsystem:windows /entry:start /nodefaultlib /safeseh:no /manifest:no /out:$B/WheelModFFB.exe $O/ffb.res $O/ffbhelper.o $O/core_ffb.c.o $O/core_crt.c.o $O/kernel32.lib $O/user32.lib $O/ole32.lib
rm -f $B/*.lib $B/*.exp
echo "Build OK: $(ls $B)"
