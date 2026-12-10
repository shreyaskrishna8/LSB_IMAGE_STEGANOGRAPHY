#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "decode.h"
#include "encode.h"
#include "types.h"
#include "common.h"

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    char *extn;
    extn = strrchr(argv[2], '.');
    if (extn == NULL || strcmp(extn, ".bmp") != 0)
    {
        printf("Invalid stego image. Use a .bmp file\n");
        return e_failure;
    }

    decInfo->stego_image_fname = argv[2];

    if (argv[3] != NULL)
    {
        decInfo->output_fname = argv[3];
    }
    else
    {
        decInfo->output_fname = NULL;
    }

    return e_success;
}

Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image =fopen(decInfo->stego_image_fname, "rb");

    if (decInfo->fptr_stego_image == NULL)
    {
        printf("Unable to open stego image\n");
        return e_failure;
    }

    return e_success;
}

Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    unsigned char byte = 0;
    for (int i = 0; i < 8; i++)
    {
        byte = (byte << 1) | (image_buffer[i] & 1);
    }
    *data = (char)byte;

    return e_success;
}

Status decode_data_from_image(char *data, int size,FILE *fptr_stego_image)
{
    char image_buffer[8];
    for (int i = 0; i < size; i++)
    {
        if (fread(image_buffer, 1, 8, fptr_stego_image) != 8)
        {
            return e_failure;
        }
        if (decode_byte_from_lsb(&data[i], image_buffer) == e_failure)
        {
            return e_failure;
        }
    }
    return e_success;
}

Status decode_magic_string(DecodeInfo *decInfo)
{
    char magic_string[sizeof(MAGIC_STRING)] = {0};

    if (decode_data_from_image(magic_string,strlen(MAGIC_STRING),decInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }
    if (strcmp(magic_string, MAGIC_STRING) != 0)
    {
        printf("Magic string verification failed\n");
        return e_failure;
    }
    printf("Magic string verified successfully\n");
    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    int extn_size = strlen(".txt");
    if (decode_data_from_image(decInfo->extn_secret_file,extn_size,decInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }
    decInfo->extn_secret_file[extn_size] = '\0';
    printf("Secret file extension: %s\n",decInfo->extn_secret_file);
    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    int size = 0;
    if (decode_data_from_image((char *)&size,sizeof(size),decInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }
    if (size < 0)
    {
        printf("Invalid secret file size\n");
        return e_failure;
    }
    decInfo->size_secret_file = size;
    printf("Secret file size: %ld bytes\n",decInfo->size_secret_file);
    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char ch;
    if (decInfo->output_fname == NULL)
    {
        decInfo->output_fname = "decoded.txt";
    }
    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");
    if (decInfo->fptr_output == NULL)
    {
        printf("Unable to create output file\n");
        return e_failure;
    }

    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
        if (decode_data_from_image(&ch, 1,decInfo->fptr_stego_image) == e_failure)
        {
            fclose(decInfo->fptr_output);
            decInfo->fptr_output = NULL;
            return e_failure;
        }
        if (fwrite(&ch, 1, 1, decInfo->fptr_output) != 1)
        {
            fclose(decInfo->fptr_output);
            decInfo->fptr_output = NULL;
            return e_failure;
        }
    }

    fclose(decInfo->fptr_output);
    decInfo->fptr_output = NULL;
    printf("Secret data decoded successfully\n");
    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    if (open_decode_files(decInfo) == e_failure)
    {
        return e_failure;
    }
    printf("Stego image opened successfully\n");
    if (fseek(decInfo->fptr_stego_image, 54, SEEK_SET) != 0)
    {
        goto next;
    }
    if (decode_magic_string(decInfo) == e_failure)
    {
        goto next;
    }
    if (decode_secret_file_extn(decInfo) == e_failure)
    {
        goto next;
    }
    if (decode_secret_file_size(decInfo) == e_failure)
    {
        goto next;
    }
    if (decode_secret_file_data(decInfo) == e_failure)
    {
        goto next;
    }

    fclose(decInfo->fptr_stego_image);
    decInfo->fptr_stego_image = NULL;
    printf("Decoding completed successfully\n");

    return e_success;

next:

    if (decInfo->fptr_stego_image != NULL)
    {
        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;
    }
    if (decInfo->fptr_output != NULL)
    {
        fclose(decInfo->fptr_output);
        decInfo->fptr_output = NULL;
    }
    printf("Decoding failed\n");
    return e_failure;
}