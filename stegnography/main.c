#include <stdio.h>
#include "encode.h"
#include "types.h"
#include<string.h>
#include "decode.h"

void help_menu(void)
{
    printf("----Help----\n\n");

    printf("For Encoding :\n");
    printf("./a.out -e [src.bmp] [secret.txt] <out.bmp>\n\n");

    printf("For Decoding :\n");
    printf("./a.out -d [out.bmp] <out.txt>\n");
}

int main(int argc,char *argv[])
{
    // Declare structure variable to store encoding information
    EncodeInfo encInfo;

    // Declare structure variable to store decoding information
    DecodeInfo decInfo;

    // Declare variable to store operation type
    OperationType check_op_type;

    // Check command-line arguments are provided or not
    if(argc < 2)
    {
        printf("Insufficient arguments\n");
        help_menu();
        return 1;
    }

    // Identify the operation type
    check_op_type = check_operation_type(argv);

    // Check whether the operation is encoding
    if(check_op_type == e_encode)
    {
        // Validate the number of arguments required for encoding
        if(argc < 4 || argc > 5)
        {
            printf("Less arguments for encoding\n");
            help_menu();
            return 1;
        }
        // Call function to validate encoding arguments
        printf("Call validation function\n");
        if(read_and_validate_encode_args(argv, &encInfo) == e_success)
        {
            // Display validation success message
            printf("Validation successful\n");

            // Call encoding function after successful validation
            printf("Call encoding\n");

            if(do_encoding(&encInfo) == e_success)
            {
                // Display encoding success message
                printf("Encoding successful\n");
            }
            else
            {
                // Display encoding failure message
                printf("Encoding failed\n");
                return 1;
            }
        }
        else
        {
            // Display validation failure message
            printf("Validation failed\n");
            return 1;
        }
    }
    else if(check_op_type == e_decode)
    {
        // Check required decoding arguments
        if (argc < 3 || argc > 4)
        {
            printf("Invalid arguments for decoding\n");
            help_menu();
            return 1;
        }

        // Validate decoding arguments
        if (read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            printf("Decoding validation successful\n");

            // Perform decoding
            if (do_decoding(&decInfo) == e_success)
            {
                printf("Decoding successful\n");
            }
            else
            {
                printf("Decoding failed\n");
                return 1;
            }
        }
        else
        {
            printf("Decoding validation failed\n");
            return 1;
        }
    }
    else
    {
        printf("Unsupported Operation\n");
        help_menu();
        return 1;
    }
    return 0;
}
