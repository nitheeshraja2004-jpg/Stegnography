#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"

/*Structure to store decoding information*/
typedef struct _DecodeInfo
{
    char *stego_image_fname;
    FILE *fptr_stego_image;

    char *secret_fname;
    FILE *fptr_secret;

    char secret_file_extn[10];
    int secret_file_extn_size;
    long secret_file_size;

} DecodeInfo;

/*Function to validate decoding arguments*/
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/*Function to perform decoding*/
Status do_decoding(DecodeInfo *decInfo);

/*Function to open required files*/
Status open_decode_files(DecodeInfo *decInfo);

/*Function to decode magic string*/
Status decode_magic_string(DecodeInfo *decInfo);

/*Function to decode secret file extension size*/
Status decode_secret_file_extn_size(DecodeInfo *decInfo);

/* Function to decode secret file extension*/
Status decode_secret_file_extn(DecodeInfo *decInfo);

/*Function to decode secret file size*/
Status decode_secret_file_size(DecodeInfo *decInfo);

/*Function to decode secret file data*/
Status decode_secret_file_data(DecodeInfo *decInfo);

/*Function to decode one byte from image data*/
char decode_byte_from_lsb(char *imageBuffer);

/*Function to decode a 32-bit size from image data*/
int decode_size_from_lsb(char *imageBuffer);

#endif