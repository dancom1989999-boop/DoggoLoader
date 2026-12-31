# Makes a pretend libil2cpp.so (tests/arm/methods.h): every class has every method that the loader asks for.
import re,glob
t=''.join(open(f).read() for f in ['src/menu.c','src/button.c','src/get.c','src/game.c','src/loader.c','src/boot.c','src/board.c','src/core.c'])
seen=set(re.findall(r'"(\.?\w+)",\s*(\d),\s*("[^"]*"|0)',t)) | {(n, a, '0') for n, a in re.findall(r'"(\.?\w+)",\s*(\d),\s*[a-z&]', t)}
l=sorted(seen); o=open('tests/arm/methods.h','w')
for i,(n,a,ty) in enumerate(l): o.write(f'__attribute__((noinline)) int f{i}(int a, int b, int c, int d) {{ calls[{i}]++; return ret(a, b, c, d); }}\n')
o.write('static const M all[] = {\n'+''.join(f'  {{ (void *)f{i}, "{n}", {a}, {ty} }},\n' for i,(n,a,ty) in enumerate(l))+'};\n')
print(len(l),'methods')
