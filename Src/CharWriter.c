/*
 * CharWriter.c
 *
 *  Created on: 8 Ara 2026
 *      Author: enesg
 */
#include "CharWriter.h"

/*
 * Eski kodda her karakter icin ayri case vardi ve her segment ayri GPIO yazmasiydi.
 * Simdi her karakter TEK bir byte: bit0 = A, bit1 = B ... bit6 = G, bit7 = DOT
 * Ornek: '7' = A + B + C = 0b00000111 = 0x07
 */
static const unsigned char digitMaskTable[10] = {
	0x3F, // 0
	0x06, // 1
	0x5B, // 2
	0x4F, // 3
	0x66, // 4
	0x6D, // 5
	0x7D, // 6
	0x07, // 7
	0x7F, // 8
	0x6F  // 9
};

// A..Z, 7 segment ile guzel gosterilemeyen harfler (K, M, V, W, X) bos birakildi
static const unsigned char letterMaskTable[26] = {
	0x77, // A
	0x7C, // B (kucuk b, buyuk B ile 8 karismasin diye)
	0x39, // C
	0x5E, // D (kucuk d)
	0x79, // E
	0x71, // F
	0x3D, // G
	0x76, // H
	0x06, // I
	0x1E, // J
	0x00, // K
	0x38, // L
	0x00, // M
	0x54, // N (kucuk n)
	0x5C, // O (kucuk o)
	0x73, // P
	0x67, // Q
	0x50, // R (kucuk r)
	0x6D, // S
	0x78, // T (kucuk t)
	0x3E, // U
	0x00, // V
	0x00, // W
	0x00, // X
	0x6E, // Y
	0x5B  // Z
};

int CharacterMaskGetter(char character) {

	if (character >= '0' && character <= '9') {
		return digitMaskTable[character - '0'];
	}

	// kucuk harfi buyuge cevir
	if (character >= 'a' && character <= 'z') {
		character = (char) (character - 32);
	}

	if (character >= 'A' && character <= 'Z') {
		return letterMaskTable[character - 'A'];
	}

	switch (character) {

	case '-':
		return 0x40; // sadece G segmenti
	case '_':
		return 0x08; // sadece D segmenti
	default:
		return 0x00; // bos
	}
}
