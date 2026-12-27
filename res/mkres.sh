#!/bin/sh
# res/mkres.sh <out.res> <file name> <description> <1=exe (manifest id 1) | 2=dll (manifest id 2)>
# Version info + manifest, so the files look like the ordinary programs they are.
OUT=$1; FN=$2; DESC=$3; MID=$4; V=1,0,1,0; VS=1.0.1.0
RC=${OUT%.res}.rc
cat > $RC <<EOR

$MID 24 "res/manifest.xml"
1 VERSIONINFO
FILEVERSION $V
PRODUCTVERSION $V
FILEOS 0x40004
FILETYPE $( [ "$MID" = 2 ] && echo 2 || echo 1 )
BEGIN
  BLOCK "StringFileInfo"
  BEGIN
    BLOCK "040904B0"
    BEGIN
      VALUE "CompanyName", "hommedenoir"
      VALUE "FileDescription", "$DESC"
      VALUE "FileVersion", "$VS"
      VALUE "InternalName", "$FN"
      VALUE "OriginalFilename", "$FN"
      VALUE "ProductName", "WheelMod Classic"
      VALUE "ProductVersion", "$VS"
      VALUE "LegalCopyright", "hommedenoir, PolyForm Noncommercial 1.0.0. Source: github.com/hommedenoir/wheelmodclassic"
      VALUE "Comments", "Steering wheel, pedals and force feedback for classic GTA games"
    END
  END
  BLOCK "VarFileInfo"
  BEGIN
    VALUE "Translation", 0x409, 1200
  END
END
EOR
llvm-rc -no-preprocess /fo $OUT $RC
