#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <limits.h>
#include "decode.h"
#include "common.h"

/* Validate decoding command-line arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    // Check encoded image extension
    char *ptr = strrchr(argv[2], '.');

    if (ptr == NULL || strcmp(ptr, ".bmp") != 0)
    {
        printf("Encoded image must be .bmp\n");
        return e_failure;
    }

    // Store encoded image filename
    decInfo->stego_image_fname = argv[2];

    // Check whether output filename is provided
    if (argv[3] != NULL)
    {
        // Validate output text file extension
        ptr = strrchr(argv[3], '.');

        if (ptr == NULL || strcmp(ptr, ".txt") != 0)
        {
            printf("Output file must be .txt\n");
            return e_failure;
        }

        // Store output filename
        decInfo->secret_fname = argv[3];
    }
    else
    {
        // Assign default output filename
        decInfo->secret_fname = "decoded.txt";
    }

    return e_success;
}

/* Open encoded image and output text file */
Status open_decode_files(DecodeInfo *decInfo)
{
    // Initialize file pointers
    decInfo->fptr_stego_image = NULL;
    decInfo->fptr_secret = NULL;

    // Open encoded image in binary read mode
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");

    if (decInfo->fptr_stego_image == NULL)
    {
        perror("Unable to open encoded image");
        return e_failure;
    }

    // Prevent overwriting the encoded image
    if (strcmp(decInfo->stego_image_fname, decInfo->secret_fname) == 0)
    {
        printf("Input and output filenames must differ\n");
        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;
        return e_failure;
    }

    // Open output text file in binary write mode
    decInfo->fptr_secret = fopen(decInfo->secret_fname, "wb");

    if (decInfo->fptr_secret == NULL)
    {
        perror("Unable to create output text file");
        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;
        return e_failure;
    }

    return e_success;
}

/* Decode one character from 8 image bytes */
char decode_byte_from_lsb(char *imageBuffer)
{
    // Initialize decoded character
    unsigned char data = 0;

    // Extract LSB from each image byte
    for (int i = 0; i < 8; i++)
    {
        // Shift previous bits and insert next bit
        data = (data << 1) |((unsigned char)imageBuffer[i] & 1);
    }

    return (char)data;
}

/* Decode a 32-bit size from 32 image bytes */
int decode_size_from_lsb(char *imageBuffer)
{
    // Initialize decoded size
    uint32_t size = 0;

    // Extract LSB from each image byte
    for (int i = 0; i < 32; i++)
    {
        // Shift previous bits and insert next bit
        size = (size << 1) | ((unsigned char)imageBuffer[i] & 1);
    }

    // Reject values that cannot fit into int
    if (size > INT_MAX)
    {
        return -1;
    }

    return (int)size;
}

/* Decode and verify magic string */
Status decode_magic_string(DecodeInfo *decInfo)
{
    // Get expected magic string length
    size_t length = strlen(MAGIC_STRING);

    // Decode each magic string character
    for (size_t i = 0; i < length; i++)
    {
        char imageBuffer[8];

        // Read 8 image bytes
        if (fread(imageBuffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            printf("Failed to read magic string\n");
            return e_failure;
        }

        // Decode one character
        char ch = decode_byte_from_lsb(imageBuffer);

        // Compare with expected magic string
        if (ch != MAGIC_STRING[i])
        {
            printf("Invalid magic string\n");
            return e_failure;
        }
    }

    printf("Magic string verified\n");
    return e_success;
}

/* Decode secret file extension size */
Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    // Declare buffer for 32 image bytes
    char imageBuffer[32];

    // Read encoded extension size
    if (fread(imageBuffer, 1, 32,decInfo->fptr_stego_image) != 32)
    {
        printf("Failed to read extension size\n");
        return e_failure;
    }

    // Decode extension size
    int size = decode_size_from_lsb(imageBuffer);

    // Validate extension size
    if (size <= 0 || size >= (int)sizeof(decInfo->secret_file_extn))
    {
        printf("Invalid extension size\n");
        return e_failure;
    }

    // Store extension size
    decInfo->secret_file_extn_size = size;

    return e_success;
}

/* Decode secret file extension */
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    // Decode each extension character
    for (int i = 0;i < decInfo->secret_file_extn_size; i++)
    {
        char imageBuffer[8];

        // Read 8 encoded image bytes
        if (fread(imageBuffer, 1, 8,decInfo->fptr_stego_image) != 8)
        {
            printf("Failed to read extension\n");
            return e_failure;
        }

        // Decode and store extension character
        decInfo->secret_file_extn[i] = decode_byte_from_lsb(imageBuffer);
    }

    // Add string terminator
    decInfo->secret_file_extn[decInfo->secret_file_extn_size] = '\0';

    printf("Decoded extension: %s\n",decInfo->secret_file_extn);

    return e_success;
}

/* Decode secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    // Declare buffer for 32 image bytes
    char imageBuffer[32];

    // Read 32 encoded image bytes
    if (fread(imageBuffer, 1, 32,decInfo->fptr_stego_image) != 32)
    {
        printf("Failed to read secret file size\n");
        return e_failure;
    }

    // Decode file size
    int size = decode_size_from_lsb(imageBuffer);

    // Validate decoded size
    if (size < 0)
    {
        printf("Invalid secret file size\n");
        return e_failure;
    }

    // Store decoded file size
    decInfo->secret_file_size = size;

    // Check remaining encoded image capacity
    long current_pos = ftell(decInfo->fptr_stego_image);

    if (current_pos < 0 ||fseek(decInfo->fptr_stego_image, 0, SEEK_END) != 0)
    {
        printf("Unable to check image size\n");
        return e_failure;
    }

    long end_pos = ftell(decInfo->fptr_stego_image);

    if (end_pos < current_pos ||(uint64_t)size > (uint64_t)(end_pos - current_pos) / 8)
    {
        printf("Secret size exceeds image capacity\n");
        return e_failure;
    }

    // Restore image pointer position
    if (fseek(decInfo->fptr_stego_image,current_pos, SEEK_SET) != 0)
    {
        return e_failure;
    }

    return e_success;
}
/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    // Decode each byte of the secret file
    for (long i = 0; i < decInfo->secret_file_size; i++)
    {
        char imageBuffer[8];

        // Read 8 encoded image bytes
        if (fread(imageBuffer, 1, 8,decInfo->fptr_stego_image) != 8)
        {
            printf("Failed to read encoded data\n");
            return e_failure;
        }

        // Decode one secret byte
        char ch = decode_byte_from_lsb(imageBuffer);

        // Write decoded byte to output file
        if (fwrite(&ch, 1, 1,decInfo->fptr_secret) != 1)
        {
            printf("Failed to write decoded data\n");
            return e_failure;
        }
    }

    return e_success;
}
/* Function to perform complete decoding */
Status do_decoding(DecodeInfo *decInfo)
{
    // Open encoded image and output file
    if (open_decode_files(decInfo) == e_failure)
    {
        printf("ERROR: Opening files failed\n");
        return e_failure;
    }

    // Declare variable to track decoding status
    Status status = e_success;

    // Skip the first 54 bytes of BMP header
    if (fseek(decInfo->fptr_stego_image, 54, SEEK_SET) != 0)
    {
        printf("ERROR: Failed to skip BMP header\n");
        status = e_failure;
    }

    // Decode and verify magic string
    if(status == e_success &&decode_magic_string(decInfo) == e_failure)
    {
        printf("ERROR: Magic string decoding failed\n");
        status = e_failure;
    }

    // Decode secret file extension size
    if(status == e_success && decode_secret_file_extn_size(decInfo) == e_failure)
    {
        printf("ERROR: Extension size decoding failed\n");
        status = e_failure;
    }

    // Decode secret file extension
    if(status == e_success && decode_secret_file_extn(decInfo) == e_failure)
    {
        printf("ERROR: Extension decoding failed\n");
        status = e_failure;
    }

    // Decode secret file size
    if(status == e_success && decode_secret_file_size(decInfo) == e_failure)
    {
        printf("ERROR: Secret file size decoding failed\n");
        status = e_failure;
    }

    // Decode secret file data
    if(status == e_success && decode_secret_file_data(decInfo) == e_failure)
    {
        printf("ERROR: Secret file data decoding failed\n");
        status = e_failure;
    }

    // Close encoded image file
    if(fclose(decInfo->fptr_stego_image) != 0)
    {
        perror("ERROR: Failed to close encoded image");
        status = e_failure;
    }

    // Close decoded output file
    if(fclose(decInfo->fptr_secret) != 0)
    {
        perror("ERROR: Failed to close decoded file");
        status = e_failure;
    }

    // Clear file pointers after closing
    decInfo->fptr_stego_image = NULL;
    decInfo->fptr_secret = NULL;

    // Check final decoding status
    if(status == e_success)
    {
        printf("INFO: Secret data decoded successfully\n");
        return e_success;
    }
    else
    {
        printf("ERROR: Decoding failed\n");
        return e_failure;
    }
}