#!/bin/sh
# Builds bin/tools/WheelFFBTest.exe (32-bit Windows console program, no SDK needed)
set -e
cd "$(dirname "$0")/.."
T="-target i686-pc-windows-msvc -O2 -ffreestanding -fno-builtin -fno-stack-protector -mno-sse -mstack-probe-size=1000000 -Wall -Wno-unused-function"
O=obj/tools; B=bin/tools; mkdir -p $O $B
for d in kernel32 user32 ole32; do llvm-dlltool -m i386 -d core/$d.def -l $O/$d.lib -k; done
for f in tools/ffbtest.c core/ffb.c core/crt.c; do clang $T -Icore -c $f -o $O/$(basename $f .c).o; done
lld-link /nologo /subsystem:console /entry:start /nodefaultlib /safeseh:no /out:$B/WheelFFBTest.exe $O/ffbtest.o $O/ffb.o $O/crt.o $O/kernel32.lib $O/user32.lib $O/ole32.lib
echo "Build OK: $B/WheelFFBTest.exe"
