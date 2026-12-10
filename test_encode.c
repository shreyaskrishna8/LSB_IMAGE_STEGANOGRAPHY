/*
  <------------------------------------LSB Image Steganography-------------------------------->

  SHREYAS KRISHNA S
  26018A
  Admission no: 26018_212

Designed and implemented a menu-driven C application for hiding and retrieving secret text files within BMP images using
the Least Significant Bit (LSB) steganography algorithm. The project follows a modular architecture with separate encoding
and decoding workflows, incorporating structured file handling, data validation, and error management.

The encoding process begins by validating the source image and secret file, verifying the image’s capacity to accommodate 
the secret data, and copying the original BMP header into the output image. The secret file’s signature, extension, size, 
and content are sequentially embedded into the image by modifying the least significant bit of each image byte. Implemented
 bit-level data encoding using bitwise masking and shifting operations to preserve the remaining image data.

The decoding process reverses the encoding algorithm by extracting LSBs from the stego image, reconstructing the embedded 
information byte by byte, validating the secret file signature, and recovering the original file extension, size, and contents. 
Applied concepts of pointers, structures, function modularization, binary file I/O, buffer management, bit manipulation, and 
conditional error handling to develop a complete file-based data embedding and extraction system in C.
*/
#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"


int main(int argc, char **argv)
{
    if (argc < 2)
    {
        printf("Not enough arguments\n");
        return e_failure;
    }

    if (check_operation_type(argv) == e_encode)
    {
        if (argc == 4 || argc == 5)
        {
            printf("We choose encoding\n");

            EncodeInfo encInfo = {0};

            if (read_and_validate_encode_args(argv, &encInfo) == e_success)
            {
                printf("Read and validate successful\n");

                if (do_encoding(&encInfo) == e_success)
                {
                    printf("Encoding successful\n");
                    return e_success;
                }
                else
                {
                    printf("Encoding failed\n");
                    return e_failure;
                }
            }
            else
            {
                printf("Read and validate unsuccessful\n");
                return e_failure;
            }
        }
        else
        {
            printf("Invalid number of arguments for encoding\n");
            return e_failure;
        }
    }
    else if (check_operation_type(argv) == e_decode)
    {
        if (argc == 3 || argc == 4)
        {
            printf("We choose decoding\n");

            DecodeInfo decInfo = {0};

            if (read_and_validate_decode_args(argv, &decInfo) == e_success)
            {
                printf("Read and validate successful\n");
                if (do_decoding(&decInfo) == e_success)
                {
                    printf("Decoding successful\n");
                    return e_success;
                }
                else
                {
                    printf("Decoding failed\n");
                    return e_failure;
                }
            }
            else
            {
                printf("Read and validate unsuccessful\n");
                return e_failure;
            }
        }
        else
        {
            printf("Invalid number of arguments for decoding\n");
            return e_failure;
        }
    }
    else
    {
        printf("Unsupported operation\n");
        return e_failure;
    }
}


OperationType check_operation_type(char *argv[])
{
    if(strcmp(argv[1],"-e")==0)
        return e_encode;
    else if(strcmp(argv[1],"-d")==0)
        return e_decode;
    else
        return e_unsupported;
}