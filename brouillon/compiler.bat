set PATH=C:\Psyq\psyq;
set PSX_PATH=C:\Psyq\psyq
set LIBRARY_PATH=C:\Psyq\lib
set C_PLUS_INCLUDE_PATH=C:\Psyq\include
set C_INCLUDE_PATH=C:\Psyq\include
set PSYQ_PATH=C:\Psyq\psyq

set COMPILER_PATH=C:\Psyq\psyq
set GO32=DPMISTACK 1000000 
set G032TMP=C:\TEMP
set TMPDIR=C:\TEMP
 
asmpsx /l img.asm, img.obj
ccpsx img.obj main.c -o main.cpe -Xo$80010000 -L c:\psyq\lib -I c:\psyq\include -l libgpu -l libgte -l libcd -l libetc -l libapi
cpe2x main.cpe