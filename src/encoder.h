#pragma once
#include <iostream>

#include "qrencode.h"

int qrcode_routine(const char*);

int compress_input_str(const char*, const char**);
int encrypt_input_str(const char*, const char**);
QRcode* qr_encode_input_string(const char*);
int qr_output_png_qrcode(QRcode*, const char*);
void free_single_qrcode(QRcode*);
void print_8bit_bitmap(int, unsigned char*);

// class encoder
// {
// private:
// 	std::string input_text;
// 	std::string encrypted_text;
// 	QRcode* qrcode;

// public:
// 	/* CONSTRUCTORS */
// 	encoder(std::string input_text);

// 	/* GETTERS */
// 	std::string get_input_text();
// 	std::string get_encrypted_text();
// 	QRcode* get_qrcode();

// 	/* SETTERS */
// 	void set_input_text(std::string);
// 	void set_encrypted_text(std::string);
// 	void set_qrcode(QRcode*);
// };
