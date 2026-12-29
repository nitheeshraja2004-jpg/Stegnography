#include <stdio.h>
#include<string.h>
#include<stdint.h>
#include "encode.h"
#include "types.h"
#include"common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");//To Open the three file and store the address in another file pointer
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

    	return e_failure;
    }

    // No failure return e_success
    return e_success;
}
/* Check operation type (encode/decode/unsupported) */
OperationType check_operation_type(char *argv[])//Operation type return -> enum like encode,decode,unsupported
{
    if(strcmp(argv[1],"-e") == 0)
    {
        return e_encode;
    }
    else if(strcmp(argv[1],"-d") == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}
/* Read and validate Encode args from argv (validate and store name in struct) */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    /*check source image*/
    if(strstr(argv[2],".bmp") != NULL)
    {
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        printf("Source image should be .bmp file\n");
        return e_failure;
    }

    /*Check secret file*/
    if(strstr(argv[3],".txt") != NULL)
    {
        encInfo->secret_fname = argv[3];
    }
    else
    {
        printf("Secret file should be .txt file\n");
        return e_failure;
    }
    
    /*check output file*/
    if(argv[4] != NULL)
    {
        if(strstr(argv[4],".bmp") != NULL)
        {
            encInfo->stego_image_fname = argv[4];
        }
        else
        {
            printf("output file should be .bmp file\n");
            return e_failure;
        }
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}
/* Perform the encoding (open files and store pointer in struct)*/
Status do_encoding(EncodeInfo *encInfo)
{
    // Open all required files
    if (open_files(encInfo) == e_failure)
    {
        printf("Opening files failed\n");
        return e_failure;
    }

    // Display success message
    printf("All files opened successfully\n");

    // Check image capacity
    if (check_capacity(encInfo) == e_failure)
    {
        printf("Capacity check failed\n");

        // Close opened files before returning
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }

    // Display capacity validation success
    printf("Capacity check successful\n");

    // Copy BMP header from source image to output image
    if (copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_failure)
    {
        printf("BMP header copying failed\n");

        // Close all opened files
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }

    // Display success message
    printf("BMP header copying completed\n");

    // Encode magic string into output image
    if (encode_magic_string(MAGIC_STRING, encInfo) == e_failure)
    {
        printf("Magic string encoding failed\n");

        // Close all opened files
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }

    // Display success message
    printf("Magic string encoded successfully\n");

    // Calculate secret file extension length
    uint extn_size = strlen(".txt");

    // Encode secret file extension size
    if (encode_secret_file_extn_size(extn_size, encInfo) == e_failure)
    {
        printf("Extension size encoding failed\n");

        // Close all opened files
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }

    // Display success message
    printf("Extension size encoded successfully\n");

    // Encode the secret file extension into the image
    if (encode_secret_file_extn(".txt", encInfo) == e_failure)
    {
        printf("Secret file extension encoding failed\n");

        // Close all opened files
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }

    // Display success message
    printf("Secret file extension encoded successfully\n");

    // Encode the secret file size into image
    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_failure)
    {
        printf("Secret file size encoding failed\n");

        // Close all opened files
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }

    // Display success message
    printf("Secret file size encoded successfully\n");

    // Encode the contents of secret file into image
    if (encode_secret_file_data(encInfo) == e_failure)
    {
        printf("Secret file data encoding failed\n");

        // Close all opened files
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }

    // Display success message
    printf("Secret file data encoded successfully\n");

    // Copy remaining source image data into output image
    if (copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_failure)
    {
        printf("Copying remaining image data failed\n");

        // Close all opened files
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);
        fclose(encInfo->fptr_stego_image);

        return e_failure;
    }

    // Display success message
    printf("Remaining image data copied successfully\n");

    // Declare variable to track file closing status
    Status status = e_success;

    // Close source image file
    if (fclose(encInfo->fptr_src_image) != 0)
    {
        perror("Failed to close source image");
        status = e_failure;
    }

    // Close secret file
    if (fclose(encInfo->fptr_secret) != 0)
    {
        perror("Failed to close secret file");
        status = e_failure;
    }

    // Close output image file
    if (fclose(encInfo->fptr_stego_image) != 0)
    {
        perror("Failed to close output image");
        status = e_failure;
    }

    // Clear file pointers after closing
    encInfo->fptr_src_image = NULL;
    encInfo->fptr_secret = NULL;
    encInfo->fptr_stego_image = NULL;

    // Check whether all files closed successfully
    if (status == e_failure)
    {
        printf("File closing failed\n");
        return e_failure;
    }

    // Display success message
    printf("All files closed successfully\n");

    // Remaining encoding steps will be done here
    return e_success;
}
/* Get file size */
// Get the total size of the secret file
uint get_file_size(FILE *fptr)
{
    long size;

    // Move file pointer to end of file
    if (fseek(fptr, 0, SEEK_END) != 0)
    {
        return 0;
    }

    // Get current file position
    size = ftell(fptr);

    // Move file pointer back to beginning
    rewind(fptr);

    // Return file size
    if (size < 0)
    {
        return 0;
    }

    return (uint)size;
}
/* Check whether source image has sufficient capacity */
Status check_capacity(EncodeInfo *encInfo)
{
    // Get source image capacity
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);

    // Get secret file size
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    // Calculate secret file extension length
    uint extn_size = strlen(".txt");

    // Calculate total image bytes required for encoding
    uint required_capacity = 16 + 32 + (extn_size * 8)+ 32 + (encInfo->size_secret_file * 8);

    // Check whether image capacity is sufficient
    if (encInfo->image_capacity >= required_capacity)
    {
        printf("Image capacity is sufficient\n");
        return e_success;
    }
    else
    {
        printf("Insufficient image capacity\n");
        return e_failure;
    }
}
/* Copy bmp image header */
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_stego_image)
{
    // Declare a temporary array to store 54 bytes of BMP header
    char buffer[54];

    // Move source file pointer to the beginning
    rewind(fptr_src_image);
 
    // Read 54 bytes from source image
    if (fread(buffer, sizeof(char), 54, fptr_src_image) != 54)
    {
        printf("Failed to read BMP header\n");
        return e_failure;
    }

    // Write 54 bytes into output image
    if (fwrite(buffer, sizeof(char), 54, fptr_stego_image) != 54)
    {
        printf("Failed to write BMP header\n");
        return e_failure;
    }

    // Check whether both file pointers are at the same position
    if (ftell(fptr_src_image) != ftell(fptr_stego_image))
    {
        printf("File pointer position mismatch\n");
        return e_failure;
    }

    // Display header copying success message
    printf("BMP header copied successfully\n");

    // Return success after copying the header
    return e_success;
}
/* Store Magic String */
// Function to encode magic string into image
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    // Call function to encode magic string
    return encode_data_to_image(magic_string, strlen(magic_string), encInfo);
}
/* Encode function, which does the real encoding */
// Function to encode secret data into image
Status encode_data_to_image(const char *data, int size, EncodeInfo *encInfo)
{
    // Declare buffer to store 8 image bytes
    char imageBuffer[8];

    // Loop through each character of data
    for (int i = 0; i < size; i++)
    {
        // Read 8 bytes from source image
        if (fread(imageBuffer, sizeof(char), 8,encInfo->fptr_src_image) != 8)
        {
            printf("Failed to read image data\n");
            return e_failure;
        }

        // Encode one character into 8 image bytes
        encode_byte_to_lsb(data[i], imageBuffer);

        // Write modified bytes into output image
        if (fwrite(imageBuffer, sizeof(char), 8, encInfo->fptr_stego_image) != 8)
        {
            printf("Failed to write encoded data\n");
            return e_failure;
        }
    }

    // Return success after encoding all characters
    return e_success;
}
/* Encode a byte into LSB of image data array */
// Function to encode one character into 8 image bytes
Status encode_byte_to_lsb(char data, char *imageBuffer)
{
    // Loop through all 8 bits of the character
    for (int i = 0; i < 8; i++)
    {
        // Extract one bit from the character
        int bit = (data >> (7 - i)) & 1;

        // Clear LSB and insert the extracted bit
        imageBuffer[i] = (imageBuffer[i] & 0xFE) | bit;
    }

    // Return success after encoding one character
    return e_success;
}
/* Encode secret file extenstion size */
// Function to encode secret file extension size
Status encode_secret_file_extn_size(uint size, EncodeInfo *encInfo)
{
    // Declare buffer to store 32 image bytes
    char imageBuffer[32];

    // Read 32 bytes from source image
    if (fread(imageBuffer, sizeof(char), 32,encInfo->fptr_src_image) != 32)
    {
        printf("Failed to read image data\n");
        return e_failure;
    }

    // Encode extension size into 32 image bytes
    encode_size_to_lsb(size, imageBuffer);

    // Write modified bytes into output image
    if (fwrite(imageBuffer, sizeof(char), 32,encInfo->fptr_stego_image) != 32)
    {
        printf("Failed to write encoded data\n");
        return e_failure;
    }

    // Return success after encoding extension size
    return e_success;
}
/* Encode a size to lsb */
// Function to encode 32-bit size into 32 image bytes
Status encode_size_to_lsb(uint size, char *imageBuffer)
{
    // Loop through all 32 bits of the size
    for (int i = 0; i < 32; i++)
    {
        // Extract one bit from the size
        int bit = (size >> (31 - i)) & 1;

        // Clear LSB and insert the extracted bit
        imageBuffer[i] = (imageBuffer[i] & 0xFE) | bit;
    }

    // Return success after encoding size
    return e_success;
}
/* Encode secret file extenstion */
// Function to encode secret file extension into image
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    // Calculate the length of the file extension
    int size = strlen(file_extn);

    // Encode extension characters into image
    if (encode_data_to_image(file_extn, size, encInfo) == e_failure)
    {
        printf("Failed to encode secret file extension\n");
        return e_failure;
    }

    // Return success after encoding extension
    return e_success;
}
/* Encode secret file size */
// Function to encode secret file size into image
Status encode_secret_file_size(uint file_size, EncodeInfo *encInfo)
{
    // Declare buffer to store 32 image bytes
    char imageBuffer[32];

    // Read 32 bytes from source image
    if (fread(imageBuffer, sizeof(char), 32,encInfo->fptr_src_image) != 32)
    {
        printf("Failed to read image data\n");
        return e_failure;
    }

    // Encode secret file size into 32 image bytes
    if (encode_size_to_lsb(file_size, imageBuffer) == e_failure)
    {
        printf("Failed to encode secret file size\n");
        return e_failure;
    }

    // Write modified bytes into output image
    if (fwrite(imageBuffer, sizeof(char), 32,encInfo->fptr_stego_image) != 32)
    {
        printf("Failed to write encoded data\n");
        return e_failure;
    }

    // Return success after encoding file size
    return e_success;
}
/* Encode secret file data*/
// Function to encode secret file data into image
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    // Declare buffer to store 8 image bytes
    char imageBuffer[8];

    // Declare variable to store one secret file byte
    char ch;

    // Loop through each byte of the secret file
    for (uint i = 0; i < encInfo->size_secret_file; i++)
    {
        // Read one byte from secret file
        if (fread(&ch, sizeof(char), 1,encInfo->fptr_secret) != 1)
        {
            printf("Failed to read secret file data\n");
            return e_failure;
        }

        // Read 8 bytes from source image
        if (fread(imageBuffer, sizeof(char), 8,encInfo->fptr_src_image) != 8)
        {
            printf("Failed to read image data\n");
            return e_failure;
        }

        // Encode secret byte into 8 image bytes
        if (encode_byte_to_lsb(ch, imageBuffer) == e_failure)
        {
            printf("Failed to encode secret byte\n");
            return e_failure;
        }

        // Write modified bytes into output image
        if (fwrite(imageBuffer, sizeof(char), 8, encInfo->fptr_stego_image) != 8)
        {
            printf("Failed to write encoded data\n");
            return e_failure;
        }
    }

    // Return success after encoding entire secret file
    return e_success;
}
/* Copy remaining image bytes from src to stego image after encoding */
// Function to copy remaining image data into output image
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    // Declare variable to store one image byte
    unsigned char ch;

    // Read one byte at a time until end of source image
    while (fread(&ch, sizeof(char), 1, fptr_src) == 1)
    {
        // Write the byte into output image
        if (fwrite(&ch, sizeof(char), 1, fptr_dest) != 1)
        {
            printf("Failed to write remaining image data\n");
            return e_failure;
        }
    }

    // Check whether reading stopped because of an error
    if (ferror(fptr_src))
    {
        printf("Failed to read remaining image data\n");
        return e_failure;
    }

    // Check whether source and output file positions match
    long src_pos = ftell(fptr_src);
    long dest_pos = ftell(fptr_dest);

    if (src_pos == -1L || dest_pos == -1L || src_pos != dest_pos)
    {
        printf("File pointer position mismatch\n");
        return e_failure;
    }

    // Return success after copying remaining image data
    return e_success;
}