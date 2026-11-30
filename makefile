CC = gcc 

all: diskinfo disklist diskget 
 
diskinfo: diskinfo.c
	$(CC) diskinfo.c -o diskinfo 

disklist: disklist.c
	$(CC) disklist.c -o disklist

diskget: diskget.c
	$(CC) diskget.c -o diskget  

clean: 
	rm -f diskinfo disklist diskget

.PHONY: all clean