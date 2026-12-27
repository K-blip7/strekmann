set -e
X=x86_64-w64-mingw32
$X-windres app.rc -O coff -o app.o
F="-std=c++17 -O2 -s -static -municode -mwindows -finput-charset=UTF-8 main.cpp app.o -lgdiplus -lgdi32 -ldwmapi -lcomdlg32 -lcomctl32 -lshell32 -lole32 -luuid -ladvapi32 -lwinhttp -lversion"
$X-g++ $F -o Strekmann.exe
$X-g++ -DSTREK_TEST $F -o StrekTest.exe
$X-g++ -static -mwindows helper.cpp -o helper.exe
