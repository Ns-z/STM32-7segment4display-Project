/*
 * Syscalls.c
 *
 *  Created on: 9 Ara 2026
 *      Author: enesg
 */

/*
 * newlib'in baslangic kodu (crt0 -> exit -> stdio) bu fonksiyonlara referans verir.
 * Bizim projede dosya/terminal yok, bu yuzden bos birakiyoruz. Bunlar olmayinca linker
 * "_close is not implemented and will always fail" uyarilari verir ve CubeIDE
 * bunlari "4 errors" diye sayabilir.
 *
 * Hepsi "weak": CubeIDE'nin kendi syscalls.c dosyasi projede varsa onunki kullanilir,
 * "multiple definition" hatasi olmaz. Yoksa buradakiler kullanilir.
 */
#include <sys/stat.h>

__attribute__((weak)) int _close(int file) {

	(void) file;
	return -1;
}

__attribute__((weak)) int _lseek(int file, int offset, int whence) {

	(void) file;
	(void) offset;
	(void) whence;
	return 0;
}

__attribute__((weak)) int _read(int file, char *buffer, int length) {

	(void) file;
	(void) buffer;
	(void) length;
	return 0;
}

__attribute__((weak)) int _write(int file, char *buffer, int length) {

	(void) file;
	(void) buffer;
	return length; // printf kullanmiyoruz, veri sessizce atilir
}

__attribute__((weak)) int _fstat(int file, struct stat *status) {

	(void) file;
	status->st_mode = S_IFCHR;
	return 0;
}

__attribute__((weak)) int _isatty(int file) {

	(void) file;
	return 1;
}
