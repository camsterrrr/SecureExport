// #define _CRT_SECURE_NO_WARNINGS 

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <pngconf.h>
#include <string.h>
#include <winbase.h>

#include "openssl/aes.h"
#include "png.h"
#include "qrencode.h"
#include "spdlog/spdlog.h"
#include "spdlog/fmt/ranges.h"
#include "zlib.h"

#include "encoder.h"

using namespace std;
using namespace spdlog;


void qrcode_terminal_print(QRcode*);
void qrcode_raw_output(QRcode*);
int normalize_qrcode_data(int, unsigned char*, unsigned char**);
void print_8bit_bitmap(int, unsigned char*);
void print_hex(const char*);

int qrcode_routine(const char* input_str) 
{
    // Result of compression won't be larger than the original buffer.
    const char* compresses_and_encrypted_input_str = (const char*) malloc(strlen(input_str) + 1);

    int result = encrypt_input_str(input_str, &compresses_and_encrypted_input_str);
    if (result || compresses_and_encrypted_input_str == nullptr)
    {
        error("Error occurred while encrypting the input data.");
        return EXIT_FAILURE;
    }

    result = compress_input_str(input_str, &compresses_and_encrypted_input_str);
    if (result || compresses_and_encrypted_input_str == nullptr)
    {
        error("Error occurred while compressing the input data.");
        return EXIT_FAILURE;
    }


    QRcode* qrcode = qr_encode_input_string(compresses_and_encrypted_input_str);
    if (qrcode == nullptr)
    {
        error("Error occurred while QR encoding the input string.");
        return EXIT_FAILURE;
    }
    info("QR Code data: {}", (char*) qrcode->data);


    result = qr_output_png_qrcode(qrcode, "qrcode.png");
    assert(result == 0);

    free((void*) compresses_and_encrypted_input_str);
    free_single_qrcode(qrcode);

    return EXIT_SUCCESS;
}

int compress_input_str(const char* input_str, const char** compresses_and_encrypted_input_str)
{
    z_stream* z_stream_obj = (z_stream*) malloc(sizeof(z_stream));
    memset(z_stream_obj, 0, sizeof(z_stream));

    if (*compresses_and_encrypted_input_str == nullptr) 
    {
        error("Buffer is uninitialized.");
        return EXIT_FAILURE;
    } 

    // Reference: https://gist.github.com/arq5x/5315739#file-zlib-example-cpp
    z_stream_obj->zalloc = Z_NULL;
    z_stream_obj->zfree = Z_NULL;
    z_stream_obj->opaque = Z_NULL;
    z_stream_obj->avail_in = strlen(input_str) + 1;
    z_stream_obj->next_in = (Bytef*) input_str; 
    z_stream_obj->avail_out = sizeof(*compresses_and_encrypted_input_str);
    z_stream_obj->next_out = (Bytef*) *compresses_and_encrypted_input_str;

    // Compression routine.
    int result = deflateInit(z_stream_obj, Z_BEST_COMPRESSION);
    result = deflate(z_stream_obj, Z_FINISH);
    result = deflateEnd(z_stream_obj);

    if (z_stream_obj->msg != nullptr || *compresses_and_encrypted_input_str == nullptr)
    {
        error("Error occurred during zlib routine: {}", z_stream_obj->msg);
        return EXIT_FAILURE;
    }

    // debug("Original: {:x}", input_str);
    // debug("Compressed: {:x}", *compresses_and_encrypted_input_str);

    print_hex((const char*) input_str);
    print_hex((const char*) *compresses_and_encrypted_input_str);

    free(z_stream_obj);

    return EXIT_SUCCESS;
}

int encrypt_input_str(const char* input_str, const char** compresses_and_encrypted_input_str)
{
    AES
    AES_cbc_encrypt(
        input_str,
        *compresses_and_encrypted_input_str,

    );

    return EXIT_SUCCESS;
}


QRcode* qr_encode_input_string(const char* compresses_and_encrypted_input_str)
{
	debug("Attempting to create QR Code for compressed and encrypted input string: \"{}\"", compresses_and_encrypted_input_str);

	QRcode* qrcode = nullptr;
	errno = 0; // Variable used by libqrencode to track internal API errors.

	int version = 0; // Library's default.
	QRencodeMode encoding_mode = QRencodeMode::QR_MODE_8; // 8-bit data encoding.
	QRecLevel high_error_correction = QRecLevel::QR_ECLEVEL_H; // Highest error correction.
	bool case_sensitive = true;

	qrcode = QRcode_encodeString(
        compresses_and_encrypted_input_str,
        version, 
        high_error_correction, 
        encoding_mode,
        case_sensitive
    );

	if (qrcode == nullptr)
	{
		if (errno == EINVAL)
		{
			error("Invalid input text provided. Please try again.");
		}
		else if (errno == ERANGE)
		{
			error("Invalid input size provided. Please try again.");
		}
		else if (errno == ENOMEM)
		{
			error("Unable to allocate memory. Please try again.");
		}
		else
		{
			debug("QRcode_encodeString API failed with errno={}.", errno);
		}

		return nullptr;
	}

	return qrcode;
}

void free_single_qrcode(QRcode* qrcode) { QRcode_free(qrcode); }

int qr_output_png_qrcode(QRcode* qrcode, const char* output_file = "qrcode.png")
{
	if (qrcode == nullptr || qrcode->data == nullptr)
	{
        error("QR Code is not initialized!");
		return EXIT_FAILURE;
	}
    
    unsigned char* data = qrcode->data;
    unsigned char* normalized_data = nullptr;
    int n = qrcode->width;
    n *= n;
    int result = normalize_qrcode_data(n, data, &normalized_data);
    if (result || normalized_data == nullptr)
    {
        error("Error when normalizing QR Code data!");
        return EXIT_FAILURE;
    }

    debug("Initializing PNG object.");
    png_image* png_image_ptr = (png_image*) malloc(sizeof(png_image));
    memset(png_image_ptr, 0, sizeof(png_image));
    png_image_ptr->version = PNG_IMAGE_VERSION;
    png_image_ptr->opaque = NULL;
    png_image_ptr->width = qrcode->width;
    png_image_ptr->height = qrcode->width;
    png_image_ptr->format = PNG_FORMAT_GRAY;
    png_image_ptr->colormap_entries = 0;

    debug("Writing image data to file.");
    result = png_image_write_to_file(
        png_image_ptr,
        "qrcode.png",
        0,
        normalized_data,
        25,
        nullptr
    );
    if (result)
    {
        debug("Result of libpng API: {} - {}", png_image_ptr->warning_or_error, png_image_ptr->message);
        return EXIT_FAILURE;
    }

    png_image_free(png_image_ptr);
    free(png_image_ptr);

    /*
     * This block of code was me trying to define a colormap. A colormap simply maps to structures
     *  within a binary. However, I don't think I was utilizing it correctly. I was defining RGP
     *  colors and attempting to apply it to a bitmap. 
     * The problem I'm trying to solve involves bitmaps, which have no PNG structure. So, when 
     *  creating a new PNG, the raw bits are interpretted as colors based on the format of the 
     *  pciture. In this case, if I use RGB, it will interpret one pixel with 3 bytes of data.
     *  QR Codes are 1-bit encoded, representing balck or white, but are encoded within a byte in
     *  libqrencode. The extra bits are described in the API, but are used for error correction, 
     *  and other things. Using the RGB format would require me to normalize the bitmap to be 
     *  24-bit encoding, not 8-bit.
     * In this solution, I used a grayscale format, which expects the bitmap to be 8-bit encoded
     *  and only colors shades of white, gray, and black. Perfect for this bitmap. To encode only
     *  black and white shades, I normalized the bitmap from libqrencode. If the LSB of the byte
     *  is 1, then the whole byte is 0xff, and if 0, the whole byte is 0x00.
     *
     *  debug("Creating color palette.");
     *  png_color* colormap_palette = (png_color*) malloc(2*sizeof(png_color));
     *  // Black maps to 0b11111111
     *  colormap_palette[0].blue = 255;
     *  colormap_palette[0].green = 255;
     *  colormap_palette[0].red = 255;
     *  // White maps to 0b00000000
     *  colormap_palette[1].blue = 0;
     *  colormap_palette[1].green = 0;
     *  colormap_palette[1].red = 0;
     */

    /*
     * This section of code reads data and writes a PNG file. However, the data that it reads is
     *  expected to already be a PNG. In this solution, we are given a QR Code bitmap, which 
     *  doesn't have any PNG structure. So, this code section doesn't actually help us. Most of 
     *  This code is standard and was taken from the libpng manual.
     *
	 *  png_struct* png_write_ptr; // Provides information/metadata to read/write the PNG file.
	 *  png_info* png_info_ptr; // Contains the data read from or written to the PNG file.
	 *  png_write_ptr = png_create_write_struct(
	 *      PNG_LIBPNG_VER_STRING, 
	 *      nullptr,
	 *  	nullptr, 
	 *      nullptr  
	 *  );
	 *  if (png_write_ptr == nullptr)
	 *  {
	 *  	error("Unable to create PNG structure.");
	 *  	return nullptr;
	 *  }
	 *  png_info_ptr = png_create_info_struct(png_write_ptr);
	 *  if (!png_info_ptr)
	 *  {
	 *  	error("Unable to create PNG supporting structure.");
	 *  	png_destroy_write_struct(&png_write_ptr, NULL);
	 *  	return nullptr;
	 *  }
     *
     *
     * I thought this code snippet was cool. Basically, if an error occurs within the API, it jumps
     *  back to this checkpoint and safely exits.
     *
	 *  // Checkpoint for libpng to safely jump to when errors occur.
	 *  if (setjmp(png_jmpbuf(png_write_ptr)))
	 *  {
	 *      error("Error occurred within libpng's internal routines. Exiting safely.");
	 *      png_destroy_write_struct(&png_write_ptr, &png_info_ptr);
	 *      fclose(fd);
	 *      return nullptr;
	 *  }
	 *
	 *  png_init_io(png_write_ptr, fd);
	 *  png_set_rows(png_write_ptr, png_info_ptr, &qrcode->data);
	 *  png_write_png(png_write_ptr, png_info_ptr, 0, NULL);
	 *  png_destroy_write_struct(&png_write_ptr, &png_info_ptr);
    */

	return EXIT_SUCCESS;
}


/*****************************************************************************/
/****************************** HELPER FUNCTIONS *****************************/
/*****************************************************************************/

void qrcode_terminal_print(QRcode* qrcode) 
{
    int n = qrcode->width;
    n *= n;
    debug("width: {0}, n*n: {1}", qrcode->width, n);
    for (int i = 0; i < n; i++) {
        if ((i % qrcode->width) == 0) 
        {
            cout << endl;
        }
        string this_bit = (qrcode->data[i] & 1) ? "  " : "##";
        cout << this_bit;
    }
    cout << endl;
}

void qrcode_raw_output(QRcode* qrcode)
{
    ofstream out_file("output.raw", ios::binary);
    if(!out_file.is_open()) {
        error("Failed to open file descriptor.");
    }

    int n = qrcode->width;
    n *= n;
    for (int i = 0; i < n; i++) {
        char byte = (qrcode->data[i] & 1) ? 0x00 : 0xff;
        out_file << byte;
    }

    out_file.close();
}

int normalize_qrcode_data(int n, unsigned char* data, unsigned char** normalized_data) 
{
    if (n == 0 || data == nullptr){ return EXIT_FAILURE; }
    string* str = new string("");

    for (int i = 0; i < n; i++)
    {
        // LSB of byte represents module being black or white.
        bool flag = data[i] & 0b00000001;
        *str += (flag) ? 0b11111111 : 0b00000000;
    }

    *normalized_data = (unsigned char*) str->c_str();

    return EXIT_SUCCESS;
}

void print_8bit_bitmap(int n, unsigned char* data_8bit)
{
    for (int i = 0; i < n; i++)
    {
        debug("{:b}", data_8bit[i]);
    }
}

void print_hex(const char* c_str) 
{
    for (int i = 0; i < strlen(c_str); i++)
    {
        printf("%x ", c_str[i]);
    }
    printf("\n");
}

// encoder::encoder(std::string input)
// {
// 	this->input_text = input_text;

// 	try
// 	{
// 		debug("Attempting to create QR Code!");

// 		int version = 0; // Library's default.
// 		QRencodeMode encoding_mode = QRencodeMode::QR_MODE_8; // 8-bit data encoding.
// 		QRecLevel high_error_correction = QRecLevel::QR_ECLEVEL_H; // Highest error correction.
// 		bool case_sensitive = true;

// 		this->qrcode = QRcode_encodeString(input.c_str(), version, high_error_correction,
// 										   encoding_mode, case_sensitive);

// 		debug("Successfully created QR Code!");
// 	}
// 	catch (...)
// 	{
// 		error("Exception occurred while creating a QR Code from the provided "
// 			  "string!");
// 	}
// 	return;
// }

// QRcode* encoder::get_qrcode() { return this->qrcode; }