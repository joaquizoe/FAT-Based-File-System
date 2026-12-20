CC = gcc 

all: diskinfo disklist diskget diskput diskdelete diskrename
 
diskinfo: diskinfo.c
	$(CC) diskinfo.c -o diskinfo 

disklist: disklist.c
	$(CC) disklist.c -o disklist

diskget: diskget.c
	$(CC) diskget.c -o diskget  

diskput: diskput.c
	$(CC) diskput.c -o diskput

diskdelete: diskdelete.c
	$(CC) diskdelete.c -o diskdelete

diskrename: diskrename.c
	$(CC) diskrename.c -o diskrename 

clean: 
	rm -f diskinfo disklist diskget diskput diskdelete diskrename

.PHONY: all clean