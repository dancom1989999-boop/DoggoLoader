#!/bin/bash
# Makes the patched game: ./patch_apk.sh AoQ-0.5.0.apk out.apk debug.keystore
# Only the player's own copy of the game goes in; nothing of the game is kept here.
set -e; A=$(readlink -f "$1"); O=$(readlink -f "$2"); K=$(readlink -f "$3"); H=$(cd "$(dirname "$0")"; pwd); W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
cp "$A" $W/g.apk; cd $W
unzip -q g.apk AndroidManifest.xml lib/armeabi-v7a/libmain.so
patchelf --add-needed libdoggoboot.so lib/armeabi-v7a/libmain.so
cp $H/out/libdoggoboot.so $H/out/libdoggo_loader.so lib/armeabi-v7a/
python3 - <<'P'
# targetSdkVersion 30 -> 29: with 30 the game may not read DCIM/AoQMods
import struct
b=bytearray(open('AndroidManifest.xml','rb').read()); p=8; ids=[]; n=0
while p<len(b):
    t,h,s=struct.unpack_from('<HHI',b,p)
    if t==0x180: ids=list(struct.unpack_from('<%dI'%((s-h)//4),b,p+h))
    if t==0x102:
        start,size,count=struct.unpack_from('<HHH',b,p+h+8)
        for i in range(count):
            q=p+h+start+i*size; name=struct.unpack_from('<I',b,q+4)[0]; ty,v=struct.unpack_from('<BI',b,q+15)
            if name<len(ids) and ids[name]==0x01010270: assert ty==0x10 and v==30,(ty,v); struct.pack_into('<I',b,q+16,29); n+=1
    p+=s
assert n==1,n; open('AndroidManifest.xml','wb').write(b)
P
zip -qd g.apk 'META-INF/*'
touch -d 1981-01-01 AndroidManifest.xml lib/armeabi-v7a/*
zip -q -X g.apk AndroidManifest.xml lib/armeabi-v7a/libmain.so lib/armeabi-v7a/libdoggoboot.so lib/armeabi-v7a/libdoggo_loader.so
rm -f "$O"; zipalign -p 4 g.apk a.apk
apksigner sign --ks "$K" --ks-key-alias androiddebugkey --ks-pass pass:android --key-pass pass:android --v1-signing-enabled true --v2-signing-enabled true --out "$O" a.apk
rm -f "$O.idsig"; apksigner verify --print-certs "$O" | grep SHA-256; zipalign -c -p 4 "$O"
